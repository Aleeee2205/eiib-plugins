#pragma once
// Frenazo — motor de tape stop (EiiB Music)
// DSP sin dependencias de JUCE para poder probarlo solo.
//
//  - Todo lo que entra se escribe en un buffer circular.
//  - Una "cabeza de lectura" avanza a la velocidad del motor (0..1).
//  - STOP: la velocidad baja de 1 a 0 en StopTime -> el audio baja de
//    pitch y se queda en silencio.
//  - START desde parado: la cabeza se coloca D muestras detrás de lo que
//    entra, con D calculado para que al terminar la rampa quede justo en
//    tiempo real (cero latencia, sin saltos).
//  - START a mitad de un stop: sube desde la velocidad actual y al final
//    hace un crossfade corto de vuelta al audio en vivo.

#include <vector>
#include <cmath>
#include <algorithm>
#include <atomic>

class TapeStopDSP
{
public:
    void prepare (double sampleRate, int numChannels, double maxTimeSeconds)
    {
        sr = sampleRate;
        bufLen = (int) std::ceil (sr * (maxTimeSeconds * 2.0 + 1.0)) + 8;
        buffers.assign ((size_t) numChannels, std::vector<float> ((size_t) bufLen, 0.0f));
        channels = numChannels;
        writePos = 0;
        delay = 0.0;
        speed = playing ? 1.0 : 0.0;
        state = playing ? State::Playing : State::Stopped;
        xfadeLen = std::max (1, (int) (0.015 * sr)); // 15 ms
        xfadePos = -1;
        gainCoef = 1.0 - std::exp (-1.0 / (0.004 * sr));
        gainSmooth = speedGain (speed);
    }

    void setStopTimeMs  (double ms) { stopMs  = std::max (1.0, ms); }
    void setStartTimeMs (double ms) { startMs = std::max (1.0, ms); }
    void setCurve (double c)        { curve = std::clamp (c, -1.0, 1.0); }

    void setPlaying (bool shouldPlay)
    {
        if (shouldPlay == playing) return;
        playing = shouldPlay;
        if (playing) beginStart(); else beginStop();
    }

    bool  isPlaying() const { return playing; }
    float getSpeed() const  { return displaySpeed.load(); }

    // procesa en el sitio: data[ch][i]
    void process (float* const* data, int numSamples)
    {
        for (int i = 0; i < numSamples; ++i)
        {
            for (int ch = 0; ch < channels; ++ch)
                buffers[(size_t) ch][(size_t) writePos] = data[ch][i];

            advanceMotor();

            const double readPos = wrap ((double) writePos - delay);
            // ganancia suavizada (~4 ms) para que no haya clicks en los extremos
            gainSmooth += (speedGain (speed) - gainSmooth) * gainCoef;
            const double g = gainSmooth;

            for (int ch = 0; ch < channels; ++ch)
            {
                float out = (float) (readHermite (ch, readPos) * g);

                if (xfadePos >= 0) // volviendo al vivo
                {
                    const float t = (float) xfadePos / (float) xfadeLen;
                    out = out * std::cos (t * 1.5707963f)
                        + buffers[(size_t) ch][(size_t) writePos] * std::sin (t * 1.5707963f);
                }
                data[ch][i] = out;
            }

            if (xfadePos >= 0 && ++xfadePos >= xfadeLen)
            {
                xfadePos = -1;
                delay = 0.0;
            }

            writePos = (writePos + 1) % bufLen;
        }
        displaySpeed.store ((float) speed);
    }

private:
    enum class State { Playing, Stopping, Stopped, Starting };

    // curva: 0 lineal, >0 cae rápido al principio, <0 aguanta y cae al final
    double exponent() const { return std::pow (4.0, curve); }

    void beginStop()
    {
        xfadePos = -1;
        rampLen = std::max (1.0, stopMs * 0.001 * sr);
        rampExp = exponent();
        rampPos = (1.0 - std::pow (std::clamp (speed, 0.0, 1.0), 1.0 / rampExp)) * rampLen;
        state = State::Stopping;
    }

    void beginStart()
    {
        rampLen = std::max (1.0, startMs * 0.001 * sr);
        rampExp = exponent();

        if (state == State::Stopped || speed <= 1e-6)
        {
            // muestras que "pierde" la rampa: len * (1 - ∫p^e dp) = len * e/(e+1)
            speed = 0.0;
            rampPos = 0.0;
            delay = std::min (rampLen * rampExp / (rampExp + 1.0), (double) bufLen - 4.0);
            catchUpAtEnd = false;
        }
        else
        {
            rampPos = std::pow (std::clamp (speed, 0.0, 1.0), 1.0 / rampExp) * rampLen;
            catchUpAtEnd = true;
        }
        state = State::Starting;
    }

    void advanceMotor()
    {
        switch (state)
        {
            case State::Playing: speed = 1.0; break;
            case State::Stopped: speed = 0.0; break;

            case State::Stopping:
            {
                rampPos += 1.0;
                const double p = std::min (1.0, rampPos / rampLen);
                speed = std::pow (1.0 - p, rampExp);
                if (p >= 1.0) { speed = 0.0; state = State::Stopped; }
                break;
            }
            case State::Starting:
            {
                rampPos += 1.0;
                const double p = std::min (1.0, rampPos / rampLen);
                speed = std::pow (p, rampExp);
                if (p >= 1.0)
                {
                    speed = 1.0;
                    state = State::Playing;
                    if (catchUpAtEnd || delay > 0.5) xfadePos = 0;
                    else delay = 0.0;
                }
                break;
            }
        }

        // escritura avanza 1, lectura avanza "speed"
        if (state != State::Stopped || delay < bufLen - 4.0)
            delay = std::clamp (delay + 1.0 - speed, 0.0, (double) bufLen - 4.0);
    }

    static double speedGain (double s)
    {
        const double k = 0.15; // fade suave por debajo del 15% de velocidad
        return s >= k ? 1.0 : (s / k) * (s / k);
    }

    double wrap (double p) const
    {
        while (p < 0.0) p += bufLen;
        while (p >= bufLen) p -= bufLen;
        return p;
    }

    float readHermite (int ch, double pos) const
    {
        const auto& b = buffers[(size_t) ch];
        const int i1 = (int) pos;
        const float f = (float) (pos - i1);
        const float y0 = b[(size_t) ((i1 - 1 + bufLen) % bufLen)];
        const float y1 = b[(size_t) i1];
        const float y2 = b[(size_t) ((i1 + 1) % bufLen)];
        const float y3 = b[(size_t) ((i1 + 2) % bufLen)];
        const float c1 = 0.5f * (y2 - y0);
        const float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
        const float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
        return ((c3 * f + c2) * f + c1) * f + y1;
    }

    double sr = 44100.0;
    int channels = 2, bufLen = 1, writePos = 0;
    std::vector<std::vector<float>> buffers;

    double stopMs = 500.0, startMs = 300.0, curve = 0.0;
    bool playing = true;
    State state = State::Playing;
    double speed = 1.0, delay = 0.0, gainSmooth = 1.0, gainCoef = 0.01;
    double rampLen = 1.0, rampPos = 0.0, rampExp = 1.0;
    bool catchUpAtEnd = false;
    int xfadeLen = 1, xfadePos = -1;
    std::atomic<float> displaySpeed { 1.0f };
};
