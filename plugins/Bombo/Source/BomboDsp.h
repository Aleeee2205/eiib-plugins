#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <cmath>

// Bombo: ducking de volumen sincronizado al tempo (estilo "sidechain sin sidechain").
namespace bombo
{
inline const juce::StringArray shapeNames { "Clasico", "Corto", "Largo", "Pegao", "Suave" };
inline const juce::StringArray rateNames  { "1/16", "1/8", "1/4", "1/2", "1 compas" };
inline constexpr double rateBeats[]       { 0.25, 0.5, 1.0, 2.0, 4.0 };

// Cuánto se agacha el volumen (1 = todo, 0 = nada) en la posición p (0..1) del ciclo
inline float envelope (int shape, float p)
{
    struct Shape { float hold, end, steep; bool exponential; };
    static constexpr Shape shapes[] = {
        { 0.02f, 0.50f, 1.5f, false }, // Clasico
        { 0.00f, 0.28f, 1.2f, false }, // Corto
        { 0.05f, 0.90f, 1.3f, false }, // Largo
        { 0.20f, 0.45f, 2.5f, false }, // Pegao
        { 0.00f, 0.75f, 2.0f, true  }, // Suave
    };
    const auto& s = shapes[juce::jlimit (0, 4, shape)];

    if (p < s.hold) return 1.0f;
    if (p >= s.end) return 0.0f;

    const float x = (p - s.hold) / (s.end - s.hold);

    if (s.exponential)
        return std::pow (1.0f - x, s.steep);

    // curva en S: arranca abajo, sube y se asienta
    const float a = std::pow (x, s.steep);
    const float b = std::pow (1.0f - x, s.steep);
    return 1.0f - a / (a + b);
}

inline const juce::StringArray modeNames { "Tempo", "Sidechain" };

class Engine
{
public:
    enum Mode { tempoMode = 0, sidechainMode = 1 };

    void prepare (double sampleRate)
    {
        sr = sampleRate;
        smoothCoef  = (float) std::exp (-1.0 / (0.0008 * sr)); // ~0.8 ms, evita clics al reiniciar el ciclo
        releaseCoef = (float) std::exp (-1.0 / (0.030 * sr));  // detector del sidechain: suelta en ~30 ms
        smoothed = 1.0f;
        scEnv = 0.0f;
        scPhase = 1.0;     // arranca sin agacharse hasta que llegue el primer golpe
        armed = true;
        holdoff = 0;
    }

    // depth 0..1, shape índice, rate índice, modo, umbral del sidechain en dB
    void setParameters (float newDepth, int newShape, int newRate, int newMode = tempoMode, float thresholdDb = -24.0f)
    {
        depth = newDepth;
        shape = newShape;
        beats = rateBeats[juce::jlimit (0, 4, newRate)];
        mode  = newMode;
        threshold = juce::Decibels::decibelsToGain (thresholdDb);
    }

    // Procesa el bloque. ppqStart = posición en negras al inicio del bloque.
    // scL / scR = entrada de sidechain (pueden ser nullptr). Devuelve la posición en negras al final del bloque.
    double process (juce::AudioBuffer<float>& buffer, double ppqStart, double bpm,
                    const float* scL = nullptr, const float* scR = nullptr)
    {
        const int numSamples  = buffer.getNumSamples();
        const int numChannels = buffer.getNumChannels();
        const double ppqPerSample = bpm / (60.0 * sr);
        // en modo sidechain el "Ritmo" define cuánto dura la bajada después de cada golpe
        const double phasePerSample = 1.0 / juce::jmax (1.0, beats * 60.0 / bpm * sr);
        const int holdoffSamples = (int) (0.03 * sr);

        double ppq = ppqStart;
        for (int i = 0; i < numSamples; ++i)
        {
            double phase;

            if (mode == sidechainMode)
            {
                float x = 0.0f;
                if (scL != nullptr) x = std::abs (scL[i]);
                if (scR != nullptr) x = juce::jmax (x, std::abs (scR[i]));

                scEnv = x > scEnv ? x : x + releaseCoef * (scEnv - x);
                if (holdoff > 0) --holdoff;

                if (armed && scEnv > threshold)
                {
                    scPhase = 0.0;          // golpe detectado: arranca la curva
                    armed = false;
                    holdoff = holdoffSamples;
                    triggered = true;
                }
                else if (! armed && holdoff == 0 && scEnv < threshold * 0.5f)
                {
                    armed = true;           // el golpe ya bajó: listo para el próximo
                }

                phase = juce::jmin (1.0, scPhase);
                scPhase += phasePerSample;
            }
            else
            {
                phase = std::fmod (ppq / beats, 1.0);
                if (phase < 0.0) phase += 1.0;
            }

            const float target = 1.0f - depth * envelope (shape, (float) phase);
            smoothed = target + smoothCoef * (smoothed - target);

            for (int ch = 0; ch < numChannels; ++ch)
                buffer.getWritePointer (ch)[i] *= smoothed;

            ppq += ppqPerSample;
        }
        return ppq;
    }

    // true si hubo un golpe de sidechain desde la última vez que se preguntó
    bool consumeTrigger() noexcept { const bool t = triggered; triggered = false; return t; }

private:
    double sr = 44100.0;
    float depth = 1.0f;
    int shape = 0;
    double beats = 1.0;
    int mode = tempoMode;
    float threshold = 0.063f;
    float smoothCoef = 0.0f, releaseCoef = 0.0f;
    float smoothed = 1.0f;

    float scEnv = 0.0f;
    double scPhase = 1.0;
    bool armed = true, triggered = false;
    int holdoff = 0;
};
} // namespace bombo
