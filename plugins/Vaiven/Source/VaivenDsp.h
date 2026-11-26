#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <cmath>

// Vaivén: autopan con LFO sincronizado al tempo.
namespace vaiven
{
inline const juce::StringArray shapeNames { "Seno", "Triangulo", "Cuadrada", "Rampa sube", "Rampa baja" };
inline const juce::StringArray rateNames  { "1/32", "1/16", "1/16T", "1/8", "1/8T", "1/8D",
                                            "1/4", "1/4T", "1/4D", "1/2", "1 compas", "2 compases", "4 compases" };
inline constexpr double rateBeats[] { 0.125, 0.25, 1.0 / 6.0, 0.5, 1.0 / 3.0, 0.75,
                                      1.0, 2.0 / 3.0, 1.5, 2.0, 4.0, 8.0, 16.0 };
inline constexpr int numRates = 13;

// Valor del LFO de -1 (izquierda) a 1 (derecha) en la posición p (0..1)
inline float lfo (int shape, float p)
{
    switch (shape)
    {
        case 0:  return std::sin (juce::MathConstants<float>::twoPi * p);
        case 1:  return p < 0.25f ? 4.0f * p : (p < 0.75f ? 2.0f - 4.0f * p : 4.0f * p - 4.0f);
        case 2:  return p < 0.5f ? 1.0f : -1.0f;
        case 3:  return 2.0f * p - 1.0f;
        case 4:  return 1.0f - 2.0f * p;
        default: return 0.0f;
    }
}

class Engine
{
public:
    void prepare (double sampleRate)
    {
        sr = sampleRate;
        smoothCoef = (float) std::exp (-1.0 / (0.004 * sr)); // ~4 ms, suaviza la cuadrada y las rampas
        smoothedPan = 0.0f;
    }

    void setParameters (int newRate, int newShape, float newDepth, float phaseOffsetDegrees)
    {
        beats  = rateBeats[juce::jlimit (0, numRates - 1, newRate)];
        shape  = newShape;
        depth  = newDepth;
        offset = phaseOffsetDegrees / 360.0f;
    }

    double process (juce::AudioBuffer<float>& buffer, double ppqStart, double bpm)
    {
        const int numSamples = buffer.getNumSamples();
        const bool stereo = buffer.getNumChannels() >= 2;
        const double ppqPerSample = bpm / (60.0 * sr);
        constexpr float quarterPi = juce::MathConstants<float>::pi * 0.25f;

        auto* left  = buffer.getWritePointer (0);
        auto* right = stereo ? buffer.getWritePointer (1) : nullptr;

        double ppq = ppqStart;
        for (int i = 0; i < numSamples; ++i)
        {
            double phase = std::fmod (ppq / beats + offset, 1.0);
            if (phase < 0.0) phase += 1.0;

            const float target = depth * lfo (shape, (float) phase);
            smoothedPan = target + smoothCoef * (smoothedPan - target);

            if (stereo)
            {
                // ley de potencia constante, sin bajar volumen en el centro
                const float angle = (smoothedPan + 1.0f) * quarterPi;
                const float gl = juce::jmin (1.0f, juce::MathConstants<float>::sqrt2 * std::cos (angle));
                const float gr = juce::jmin (1.0f, juce::MathConstants<float>::sqrt2 * std::sin (angle));
                left[i]  *= gl;
                right[i] *= gr;
            }

            ppq += ppqPerSample;
            lastPhase = (float) phase;
        }

        lastPan = smoothedPan;
        return ppq;
    }

    float getPhase() const noexcept { return lastPhase; }
    float getPan() const noexcept   { return lastPan; }

private:
    double sr = 44100.0;
    double beats = 1.0;
    int shape = 0;
    float depth = 1.0f, offset = 0.0f;
    float smoothCoef = 0.0f, smoothedPan = 0.0f;
    float lastPhase = 0.0f, lastPan = 0.0f;
};
} // namespace vaiven
