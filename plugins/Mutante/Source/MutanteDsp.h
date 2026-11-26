#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>
#include <vector>
#include <cmath>

// Mutante: cambio de tono y de formante por separado (phase vocoder + envolvente espectral).
namespace mutante
{
class PitchFormantShifter
{
public:
    static constexpr int fftOrder = 11;
    static constexpr int N        = 1 << fftOrder;   // 2048
    static constexpr int osamp    = 4;
    static constexpr int hop      = N / osamp;       // 512
    static constexpr int half     = N / 2;
    static constexpr int fifoLatency = N - hop;      // posición de arranque del FIFO
    static constexpr int latency  = N;               // latencia real: 2048 muestras (~43 ms a 48k)

    void prepare (double sampleRate)
    {
        sr = sampleRate;
        window.resize (N);
        for (int i = 0; i < N; ++i)
            window[(size_t) i] = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * (float) i / (float) N);

        // El corte del lifter define qué tan "suave" es la envolvente (por debajo del período de la voz)
        lifter = juce::jlimit (12, 120, (int) std::round (sr * 0.0012));

        fftData.assign ((size_t) 2 * N, 0.0f);
        cepData.assign ((size_t) 2 * N, 0.0f);
        inFifo.assign (N, 0.0f);
        outFifo.assign (N, 0.0f);
        outAccum.assign ((size_t) 2 * N, 0.0f);
        lastPhase.assign (half + 1, 0.0f);
        sumPhase.assign (half + 1, 0.0f);
        anaMag.assign (half + 1, 0.0f);
        anaPhase.assign (half + 1, 0.0f);
        srcBin.assign (half + 1, -1);
        excit.assign (half + 1, 0.0f);
        peaks.assign (half + 1, 0);
        anaFreq.assign (half + 1, 0.0f);
        env.assign (half + 1, 1.0f);
        synMag.assign (half + 1, 0.0f);
        synFreq.assign (half + 1, 0.0f);
        rover = fifoLatency;
        levelGain = 1.0f;

        // Calibrar la escala de la FFT (JUCE puede usar distintos motores según la plataforma)
        std::fill (fftData.begin(), fftData.end(), 0.0f);
        fftData[0] = 1.0f;
        fft.performRealOnlyForwardTransform (fftData.data());
        fft.performRealOnlyInverseTransform (fftData.data());
        const float roundTrip = std::abs (fftData[0]) > 1.0e-9f ? fftData[0] : 1.0f;
        // Hann^2 solapado x4 suma 1.5
        outScale = 1.0f / (roundTrip * 1.5f);
        std::fill (fftData.begin(), fftData.end(), 0.0f);
    }

    void setParameters (float pitchSemitones, float formantSemitones, bool robotMode)
    {
        pitchRatio   = std::pow (2.0f, pitchSemitones / 12.0f);
        formantRatio = std::pow (2.0f, formantSemitones / 12.0f);
        robot = robotMode;
    }

    float processSample (float x)
    {
        inFifo[(size_t) rover] = x;
        const float y = outFifo[(size_t) (rover - fifoLatency)];
        if (++rover >= N)
        {
            rover = fifoLatency;
            processFrame();
        }
        return y;
    }

private:
    static float wrapPi (float x)
    {
        x = std::fmod (x + juce::MathConstants<float>::pi, juce::MathConstants<float>::twoPi);
        if (x < 0.0f) x += juce::MathConstants<float>::twoPi;
        return x - juce::MathConstants<float>::pi;
    }

    void computeEnvelope()
    {
        // log-magnitud simétrica -> cepstrum -> lifter -> envolvente suave
        std::fill (cepData.begin(), cepData.end(), 0.0f);
        for (int k = 0; k <= half; ++k)
        {
            const float lm = std::log (anaMag[(size_t) k] + 1.0e-9f);
            cepData[(size_t) k] = lm;
            if (k > 0 && k < half)
                cepData[(size_t) (N - k)] = lm;
        }
        fft.performRealOnlyForwardTransform (cepData.data());

        // nos quedamos con la parte real (el cepstrum de una señal simétrica es real)
        for (int n = 0; n < N; ++n)
        {
            const int q = n <= half ? n : N - n;
            float w = 0.0f;
            if (q < lifter)
                w = 0.5f + 0.5f * std::cos (juce::MathConstants<float>::pi * (float) q / (float) lifter);
            cepData[(size_t) n] = cepData[(size_t) (2 * n)] * w;  // se lee antes de sobrescribir (2n >= n)
        }
        for (int n = N; n < 2 * N; ++n)
            cepData[(size_t) n] = 0.0f;

        fft.performRealOnlyForwardTransform (cepData.data());
        const float norm = 1.0f / (float) N;
        for (int k = 0; k <= half; ++k)
            env[(size_t) k] = std::exp (cepData[(size_t) (2 * k)] * norm);
    }

    float envelopeAt (float bin) const
    {
        if (bin <= 0.0f)          return env[0];
        if (bin >= (float) half)  return env[(size_t) half];
        const int i = (int) bin;
        const float f = bin - (float) i;
        return env[(size_t) i] + f * (env[(size_t) i + 1] - env[(size_t) i]);
    }

    void processFrame()
    {
        constexpr float twoPi = juce::MathConstants<float>::twoPi;
        const float expct = twoPi * (float) hop / (float) N;

        // --- análisis ---
        for (int i = 0; i < N; ++i)
        {
            fftData[(size_t) i] = inFifo[(size_t) i] * window[(size_t) i];
            fftData[(size_t) (N + i)] = 0.0f;
        }
        fft.performRealOnlyForwardTransform (fftData.data());

        for (int k = 0; k <= half; ++k)
        {
            const float re = fftData[(size_t) (2 * k)];
            const float im = fftData[(size_t) (2 * k + 1)];
            const float mag = std::sqrt (re * re + im * im);
            const float phase = std::atan2 (im, re);

            float d = phase - lastPhase[(size_t) k];
            lastPhase[(size_t) k] = phase;
            d -= (float) k * expct;
            d = wrapPi (d);
            anaMag[(size_t) k]   = mag;
            anaPhase[(size_t) k] = phase;
            anaFreq[(size_t) k] = (float) k + d * (float) osamp / twoPi;
        }

        computeEnvelope();

        // --- mover tono (la excitación) y formante (la envolvente) por separado ---
        std::fill (synMag.begin(), synMag.end(), 0.0f);
        std::fill (synFreq.begin(), synFreq.end(), 0.0f);
        std::fill (srcBin.begin(), srcBin.end(), -1);

        // excitación = espectro sin la envolvente
        for (int k = 0; k <= half; ++k)
            excit[(size_t) k] = anaMag[(size_t) k] / (env[(size_t) k] + 1.0e-9f);

        // cada bin de salida "jala" del bin de entrada correspondiente (sin huecos al subir el tono)
        for (int j = 0; j <= half; ++j)
        {
            const float src = (float) j / pitchRatio;
            if (src > (float) half - 1.0f) break;
            const int k0 = (int) src;
            const float frac = src - (float) k0;
            const int kn = frac < 0.5f ? k0 : k0 + 1;
            synMag[(size_t) j]  = excit[(size_t) k0] + frac * (excit[(size_t) k0 + 1] - excit[(size_t) k0]);
            synFreq[(size_t) j] = anaFreq[(size_t) kn] * pitchRatio;
            srcBin[(size_t) j]  = kn;
        }

        for (int k = 0; k <= half; ++k)
            synMag[(size_t) k] *= envelopeAt ((float) k / formantRatio);

        // mantener el volumen parejo: misma energía que la entrada en cada frame
        const bool identity = ! robot && std::abs (pitchRatio - 1.0f) < 1.0e-4f && std::abs (formantRatio - 1.0f) < 1.0e-4f;
        float targetGain = 1.0f;
        if (! identity)
        {
            double eIn = 0.0, eOut = 0.0;
            for (int k = 0; k <= half; ++k)
            {
                eIn  += (double) anaMag[(size_t) k] * anaMag[(size_t) k];
                eOut += (double) synMag[(size_t) k] * synMag[(size_t) k];
            }
            if (eOut > 1.0e-12 && eIn > 1.0e-12)
                targetGain = juce::jlimit (0.25f, 4.0f, (float) std::sqrt (eIn / eOut));
        }
        levelGain += 0.5f * (targetGain - levelGain);
        for (int k = 0; k <= half; ++k)
            synMag[(size_t) k] *= levelGain;

        // --- síntesis ---
        const bool samePitch = std::abs (pitchRatio - 1.0f) < 1.0e-4f;

        if (! robot && ! samePitch)
        {
            // phase locking: los picos acumulan fase y los bins vecinos los siguen,
            // así cada armónico se mantiene compacto (menos sonido "aguado")
            int numPeaks = 0;
            for (int k = 0; k <= half; ++k)
            {
                const float m = synMag[(size_t) k];
                if (m <= 0.0f || srcBin[(size_t) k] < 0) continue;
                bool isPeak = true;
                for (int j = k - 2; j <= k + 2 && isPeak; ++j)
                    if (j != k && j >= 0 && j <= half && synMag[(size_t) j] > m)
                        isPeak = false;
                if (isPeak) peaks[(size_t) numPeaks++] = k;
            }

            for (int i = 0; i < numPeaks; ++i)
            {
                const int k = peaks[(size_t) i];
                float d = synFreq[(size_t) k] - (float) k;
                d = twoPi * d / (float) osamp;
                d += (float) k * expct;
                sumPhase[(size_t) k] = wrapPi (sumPhase[(size_t) k] + d);
            }

            int pi = 0;
            for (int k = 0; k <= half; ++k)
            {
                if (numPeaks == 0 || srcBin[(size_t) k] < 0) { sumPhase[(size_t) k] = 0.0f; continue; }
                while (pi + 1 < numPeaks && std::abs (peaks[(size_t) pi + 1] - k) < std::abs (peaks[(size_t) pi] - k))
                    ++pi;
                const int pk = peaks[(size_t) pi];
                if (pk == k) continue;
                // con ventana Hann centrada, los bins vecinos a un pico alternan fase en pi
                sumPhase[(size_t) k] = wrapPi (sumPhase[(size_t) pk]
                                               + juce::MathConstants<float>::pi * (float) (k - pk));
            }
        }

        for (int k = 0; k <= half; ++k)
        {
            float phase;
            if (robot)
                phase = juce::MathConstants<float>::pi * (float) k;   // fase fija -> voz robótica monótona
            else if (samePitch)
                phase = sumPhase[(size_t) k] = anaPhase[(size_t) k];  // sin cambio de tono: transparente
            else
                phase = sumPhase[(size_t) k];

            const float m = synMag[(size_t) k];
            fftData[(size_t) (2 * k)]     = m * std::cos (phase);
            fftData[(size_t) (2 * k + 1)] = m * std::sin (phase);
        }
        fftData[1] = 0.0f;                      // DC sin parte imaginaria
        fftData[(size_t) (2 * half + 1)] = 0.0f; // Nyquist igual
        for (int k = half + 1; k < N; ++k)
        {
            fftData[(size_t) (2 * k)]     =  fftData[(size_t) (2 * (N - k))];
            fftData[(size_t) (2 * k + 1)] = -fftData[(size_t) (2 * (N - k) + 1)];
        }

        fft.performRealOnlyInverseTransform (fftData.data());

        for (int i = 0; i < N; ++i)
            outAccum[(size_t) i] += window[(size_t) i] * fftData[(size_t) i] * outScale;

        for (int i = 0; i < hop; ++i)
            outFifo[(size_t) i] = outAccum[(size_t) i];

        std::move (outAccum.begin() + hop, outAccum.begin() + hop + N, outAccum.begin());
        std::fill (outAccum.begin() + N, outAccum.end(), 0.0f);
        std::move (inFifo.begin() + hop, inFifo.end(), inFifo.begin());
    }

    juce::dsp::FFT fft { fftOrder };
    double sr = 44100.0;
    int lifter = 50;
    int rover = fifoLatency;
    float outScale = 1.0f;
    float levelGain = 1.0f;
    float pitchRatio = 1.0f, formantRatio = 1.0f;
    bool robot = false;

    std::vector<float> window, fftData, cepData, inFifo, outFifo, outAccum;
    std::vector<float> lastPhase, sumPhase, anaMag, anaPhase, anaFreq, env, synMag, synFreq, excit;
    std::vector<int> srcBin, peaks;
};

// Delay simple para alinear la señal seca con la procesada
class DryDelay
{
public:
    void prepare (int delaySamples)
    {
        buf.assign ((size_t) delaySamples + 1, 0.0f);
        pos = 0;
    }
    float process (float x)
    {
        buf[(size_t) pos] = x;
        pos = (pos + 1) % (int) buf.size();
        return buf[(size_t) pos];
    }
private:
    std::vector<float> buf;
    int pos = 0;
};

inline float drive (float x, float amount)
{
    if (amount <= 0.0001f) return x;
    const float g = 1.0f + 9.0f * amount;
    return std::tanh (g * x) / std::pow (g, 0.6f);
}
} // namespace mutante
