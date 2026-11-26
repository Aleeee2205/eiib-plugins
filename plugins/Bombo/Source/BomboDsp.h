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

class Engine
{
public:
    void prepare (double sampleRate)
    {
        sr = sampleRate;
        smoothCoef = (float) std::exp (-1.0 / (0.0008 * sr)); // ~0.8 ms, evita clics al reiniciar el ciclo
        smoothed = 1.0f;
    }

    // depth 0..1, shape índice, rate índice
    void setParameters (float newDepth, int newShape, int newRate)
    {
        depth = newDepth;
        shape = newShape;
        beats = rateBeats[juce::jlimit (0, 4, newRate)];
    }

    // Procesa el bloque. ppqStart = posición en negras al inicio del bloque.
    // Devuelve la posición en negras al final del bloque.
    double process (juce::AudioBuffer<float>& buffer, double ppqStart, double bpm)
    {
        const int numSamples  = buffer.getNumSamples();
        const int numChannels = buffer.getNumChannels();
        const double ppqPerSample = bpm / (60.0 * sr);

        double ppq = ppqStart;
        for (int i = 0; i < numSamples; ++i)
        {
            double phase = std::fmod (ppq / beats, 1.0);
            if (phase < 0.0) phase += 1.0;

            const float target = 1.0f - depth * envelope (shape, (float) phase);
            smoothed = target + smoothCoef * (smoothed - target);

            for (int ch = 0; ch < numChannels; ++ch)
                buffer.getWritePointer (ch)[i] *= smoothed;

            ppq += ppqPerSample;
            lastPhase = (float) phase;
        }
        return ppq;
    }

    float getPhase() const noexcept { return lastPhase; }

private:
    double sr = 44100.0;
    float depth = 1.0f;
    int shape = 0;
    double beats = 1.0;
    float smoothCoef = 0.0f;
    float smoothed = 1.0f;
    float lastPhase = 0.0f;
};
} // namespace bombo
