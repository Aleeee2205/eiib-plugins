#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>
#include <vector>
#include <cmath>
#include <cstdint>

// Mutante: cambio de tono y de formante por separado, pensado para voz.
//
// Motor PSOLA en el dominio del tiempo (como los pitch shifters de voz tipo AlterBoy):
//  1. Detecta el período de la voz (YIN) y pone marcas, una por cada ciclo.
//  2. Corta "granos" de dos ciclos alrededor de cada marca.
//  3. Los vuelve a pegar más juntos (sube el tono) o más separados (baja el tono).
//     Como cada grano conserva su forma de onda, el timbre y el formante no se mueven.
//  4. El formante se mueve estirando o encogiendo cada grano por dentro.
// Las partes sin tono (s, f, sh, respiraciones) se dejan sin cambio de tono para que
// no salgan zumbando. El vibrato y los cambios naturales de la voz se conservan.
namespace mutante
{
class PitchFormantShifter
{
public:
    static constexpr double minF0 = 75.0;    // voz más grave que se sigue
    static constexpr double maxF0 = 900.0;   // voz más aguda que se sigue
    static constexpr double robotHz = 130.0; // nota fija del modo robot (antes de mover el tono)

    void prepare (double sampleRate)
    {
        sr = sampleRate;
        tMax = sr / minF0;
        tMin = sr / maxF0;
        latency = (int) std::ceil (3.5 * tMax) + 4;
        hOutMax = (double) latency - 1.5 * tMax - 6.0;

        decim = sr > 60000.0 ? 4 : 2;
        yinW   = (int) std::ceil (tMax / decim);
        yinMin = juce::jmax (2, (int) std::floor (tMin / decim));
        yinMax = yinW;
        hopA = 64 * decim;

        inBuf.assign (ringSize, 0.0f);
        outBuf.assign (ringSize, 0.0f);
        decBuf.assign (decRing, 0.0f);
        yinD.assign ((size_t) yinMax + 2, 0.0f);

        n = 0;
        decAcc = 0.0f; decCount = 0; decPos = 0;
        curT = (float) (sr / 200.0); curVoiced = false;
        hist[0] = hist[1] = hist[2] = curT;
        markHead = markTail = 0;
        lastMark = 0.0;
        nextOut = 0.0;
        identityMix = 1.0f;
        identStep = (float) (1.0 / (0.02 * sr));
    }

    int getLatency() const noexcept { return latency; }

    void setParameters (float pitchSemitones, float formantSemitones, bool robotMode)
    {
        pitchRatio   = std::pow (2.0, pitchSemitones / 12.0);
        formantRatio = std::pow (2.0, formantSemitones / 12.0);
        robot = robotMode;
    }

    float processSample (float x)
    {
        inBuf[(size_t) (n & ringMask)] = x;

        // señal reducida para detectar el tono
        decAcc += x;
        if (++decCount == decim)
        {
            decBuf[(size_t) (decPos & decMask)] = decAcc / (float) decim;
            ++decPos; decAcc = 0.0f; decCount = 0;
        }
        if (n % hopA == 0 && decPos > (int64_t) (yinW + yinMax + 2))
            analyse();

        extendMarks();

        while ((double) n >= nextOut + 1.5 * tMax + 4.0)
            synthGrain();

        const int64_t c = n - latency;
        const size_t ci = (size_t) (c & ringMask);
        const float wet = outBuf[ci];
        outBuf[ci] = 0.0f;
        const float dry = c >= 0 ? inBuf[ci] : 0.0f;

        // sin cambios -> la señal pasa limpia (con la misma latencia)
        const bool identity = ! robot && std::abs (pitchRatio - 1.0) < 1.0e-4 && std::abs (formantRatio - 1.0) < 1.0e-4;
        identityMix = identity ? juce::jmin (1.0f, identityMix + identStep)
                               : juce::jmax (0.0f, identityMix - identStep);

        ++n;
        return wet + identityMix * (dry - wet);
    }

private:
    static constexpr int ringSize = 1 << 16;
    static constexpr int64_t ringMask = ringSize - 1;
    static constexpr int decRing = 1 << 13;
    static constexpr int64_t decMask = decRing - 1;
    static constexpr int maxMarks = 2048;

    struct Mark { double pos; float period; bool voiced; };

    // ---- detección de tono (YIN) sobre la señal reducida ----
    void analyse()
    {
        const int64_t start = decPos - (yinW + yinMax);
        double energy = 0.0;
        for (int j = 0; j < yinW + yinMax; ++j)
        {
            const float v = decBuf[(size_t) ((start + j) & decMask)];
            energy += (double) v * v;
        }
        const double rmsLevel = std::sqrt (energy / (yinW + yinMax));

        bool voiced = false;
        float period = (float) (sr / 200.0);

        if (rmsLevel > 3.0e-4)
        {
            yinD[0] = 1.0f;
            double running = 0.0;
            for (int tau = 1; tau <= yinMax; ++tau)
            {
                double d = 0.0;
                for (int j = 0; j < yinW; ++j)
                {
                    const float a = decBuf[(size_t) ((start + j) & decMask)];
                    const float b = decBuf[(size_t) ((start + j + tau) & decMask)];
                    d += (double) (a - b) * (a - b);
                }
                running += d;
                yinD[(size_t) tau] = running > 0.0 ? (float) (d * tau / running) : 1.0f;
            }

            int best = -1;
            for (int tau = yinMin; tau < yinMax; ++tau)
            {
                if (yinD[(size_t) tau] < 0.15f)
                {
                    while (tau + 1 < yinMax && yinD[(size_t) tau + 1] < yinD[(size_t) tau]) ++tau;
                    best = tau;
                    break;
                }
            }
            if (best < 0)
            {
                best = yinMin;
                for (int tau = yinMin; tau < yinMax; ++tau)
                    if (yinD[(size_t) tau] < yinD[(size_t) best]) best = tau;
                if (yinD[(size_t) best] > 0.3f) best = -1;
            }

            if (best > 0)
            {
                double t = (double) best;
                if (best > 1 && best < yinMax)
                {
                    const double a = yinD[(size_t) best - 1], b = yinD[(size_t) best], c = yinD[(size_t) best + 1];
                    const double den = a - 2.0 * b + c;
                    if (std::abs (den) > 1.0e-12) t += juce::jlimit (-0.5, 0.5, 0.5 * (a - c) / den);
                }
                period = (float) (t * decim);
                voiced = true;
            }
        }

        if (voiced)
        {
            // mediana de 3 para quitar saltos de octava sueltos
            hist[0] = hist[1]; hist[1] = hist[2]; hist[2] = period;
            float a = hist[0], b = hist[1], c = hist[2];
            float med = juce::jmax (juce::jmin (a, b), juce::jmin (juce::jmax (a, b), c));
            curT = curVoiced ? med : period;
        }
        else
        {
            curT = (float) (sr / 200.0);
        }
        curVoiced = voiced;
    }

    // ---- marcas de análisis: una por ciclo ----
    void extendMarks()
    {
        const double known = (double) n - tMax;
        while (lastMark + curT <= known)
        {
            lastMark += curT;
            marks[markTail % maxMarks] = { lastMark, curT, curVoiced };
            ++markTail;
            if (markTail - markHead >= maxMarks) ++markHead;
        }
    }

    float readInput (double pos) const
    {
        const double fl = std::floor (pos);
        const int64_t i = (int64_t) fl;
        const float f = (float) (pos - fl);
        const float y0 = inBuf[(size_t) ((i - 1) & ringMask)];
        const float y1 = inBuf[(size_t) (i & ringMask)];
        const float y2 = inBuf[(size_t) ((i + 1) & ringMask)];
        const float y3 = inBuf[(size_t) ((i + 2) & ringMask)];
        const float c1 = 0.5f * (y2 - y0);
        const float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
        const float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
        return ((c3 * f + c2) * f + c1) * f + y1;
    }

    // ---- síntesis: pega un grano en la próxima marca de salida ----
    void synthGrain()
    {
        // descartar marcas viejas
        while (markTail - markHead > 1 && marks[(markHead + 1) % maxMarks].pos <= nextOut)
            ++markHead;

        Mark m { nextOut, curT, false };
        if (markTail > markHead)
        {
            m = marks[markHead % maxMarks];
            if (markTail - markHead > 1)
            {
                const Mark& nx = marks[(markHead + 1) % maxMarks];
                if (std::abs (nx.pos - nextOut) < std::abs (m.pos - nextOut)) m = nx;
            }
        }

        const double T0 = juce::jlimit (tMin, tMax, (double) m.period);
        double pOut = T0;
        if (m.voiced)
            pOut = robot ? sr / (robotHz * pitchRatio) : T0 / pitchRatio;

        // al subir el tono el grano mide dos ciclos de salida (si no, se cancelan entre sí)
        const double base = juce::jmin (T0, pOut);
        const double hOut = juce::jmin (base / formantRatio, hOutMax);
        const double hIn  = hOut * formantRatio;

        // mismo volumen sin importar cuánto se solapan los granos
        const double overlap = hOut / pOut;
        const double gain = overlap >= 1.0 ? 1.0 / overlap : 1.0 / std::sqrt (overlap);

        const int64_t i0 = (int64_t) std::ceil (nextOut - hOut);
        const int64_t i1 = (int64_t) std::floor (nextOut + hOut);
        const double invH = 1.0 / hOut;
        const double ratioIn = hIn / hOut;
        for (int64_t i = i0; i <= i1; ++i)
        {
            const double u = ((double) i - nextOut) * invH;
            const double w = 0.5 + 0.5 * std::cos (juce::MathConstants<double>::pi * u);
            const double src = m.pos + ((double) i - nextOut) * ratioIn;
            outBuf[(size_t) (i & ringMask)] += (float) (w * gain) * readInput (src);
        }

        nextOut += juce::jmax (pOut, 8.0);
    }

    double sr = 44100.0, tMax = 588.0, tMin = 49.0, hOutMax = 1000.0;
    int latency = 2048;
    int decim = 2, yinW = 300, yinMin = 4, yinMax = 300, hopA = 128;
    double pitchRatio = 1.0, formantRatio = 1.0;
    bool robot = false;

    std::vector<float> inBuf, outBuf, decBuf, yinD;
    int64_t n = 0, decPos = 0;
    float decAcc = 0.0f; int decCount = 0;
    float curT = 220.0f; bool curVoiced = false;
    float hist[3] {};
    Mark marks[maxMarks] {};
    int64_t markHead = 0, markTail = 0;
    double lastMark = 0.0, nextOut = 0.0;
    float identityMix = 1.0f, identStep = 0.001f;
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
