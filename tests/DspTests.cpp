// Pruebas offline del DSP: se corren sin DAW y escriben WAVs para escuchar.
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_dsp/juce_dsp.h>
#include "BomboDsp.h"
#include "MutanteDsp.h"
#include "VaivenDsp.h"
#include <iostream>

static int failures = 0;
static void check (bool ok, const juce::String& what)
{
    std::cout << (ok ? "  [OK]   " : "  [FAIL] ") << what << std::endl;
    if (! ok) ++failures;
}

static void writeWav (const juce::AudioBuffer<float>& b, double sr, const juce::String& name)
{
    juce::File f = juce::File::getCurrentWorkingDirectory().getChildFile (name);
    f.deleteFile();
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (new juce::FileOutputStream (f), sr,
                                                (unsigned) b.getNumChannels(), 24, {}, 0));
    if (w) w->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
}

// frecuencia estimada por cruces por cero (para tonos puros)
static double estimateFreq (const float* x, int start, int len, double sr)
{
    int crossings = 0; double first = -1, last = -1;
    for (int i = start + 1; i < start + len; ++i)
        if (x[i - 1] <= 0.0f && x[i] > 0.0f)
        {
            const double t = (i - 1) + (-x[i - 1]) / (x[i] - x[i - 1]);
            if (first < 0) first = t;
            last = t; ++crossings;
        }
    return crossings > 1 ? sr * (crossings - 1) / (last - first) : 0.0;
}

// frecuencia por autocorrelación (para sonidos con armónicos, como la voz)
static double estimateFreqAC (const float* x, int start, int len, double sr)
{
    const int tmin = (int) (sr / 1000.0), tmax = (int) (sr / 60.0);
    std::vector<double> r ((size_t) tmax + 2, 0.0);
    for (int tau = tmin - 1; tau <= tmax + 1; ++tau)
    {
        double num = 0, e1 = 0, e2 = 0;
        for (int i = start; i < start + len; ++i)
        {
            num += (double) x[i] * x[i + tau]; e1 += (double) x[i] * x[i]; e2 += (double) x[i + tau] * x[i + tau];
        }
        r[(size_t) tau] = num / (std::sqrt (e1 * e2) + 1e-12);
    }
    double gmax = 0;
    for (int tau = tmin; tau <= tmax; ++tau) gmax = std::max (gmax, r[(size_t) tau]);
    for (int tau = tmin; tau <= tmax; ++tau)
        if (r[(size_t) tau] > 0.9 * gmax && r[(size_t) tau] >= r[(size_t) tau - 1] && r[(size_t) tau] >= r[(size_t) tau + 1])
        {
            const double a = r[(size_t) tau - 1], b = r[(size_t) tau], c = r[(size_t) tau + 1];
            const double d = a - 2 * b + c;
            return sr / (tau + (std::abs (d) > 1e-12 ? 0.5 * (a - c) / d : 0.0));
        }
    return 0.0;
}

static double rms (const float* x, int start, int len)
{
    double s = 0; for (int i = start; i < start + len; ++i) s += (double) x[i] * x[i];
    return std::sqrt (s / len);
}

// centroide espectral (para ver si el formante se mueve)
static double centroid (const float* x, int start, double sr)
{
    constexpr int order = 13, n = 1 << order;
    juce::dsp::FFT fft (order);
    std::vector<float> d (2 * n, 0.0f);
    for (int i = 0; i < n; ++i)
        d[(size_t) i] = x[start + i] * (0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * i / n));
    fft.performFrequencyOnlyForwardTransform (d.data());
    double num = 0, den = 0;
    for (int k = 1; k < n / 2; ++k) { num += k * (double) d[(size_t) k]; den += d[(size_t) k]; }
    return (num / den) * sr / n;
}

static void testMutante (double sr)
{
    std::cout << "Mutante @ " << sr << " Hz" << std::endl;
    const int len = (int) (sr * 3);
    const int lat = [&] { mutante::PitchFormantShifter t; t.prepare (sr); return t.getLatency(); }();

    // 1) Transparencia: tono 0, formante 0 -> igual a la entrada retrasada
    {
        juce::AudioBuffer<float> in (1, len), out (1, len);
        juce::Random rnd (1);
        for (int i = 0; i < len; ++i)
            in.setSample (0, i, 0.3f * std::sin (2.0 * juce::MathConstants<double>::pi * 220.0 * i / sr)
                               + 0.2f * std::sin (2.0 * juce::MathConstants<double>::pi * 1337.0 * i / sr));
        mutante::PitchFormantShifter s; s.prepare (sr); s.setParameters (0, 0, false);
        for (int i = 0; i < len; ++i) out.setSample (0, i, s.processSample (in.getSample (0, i)));
        double err = 0, ref = 0;
        for (int i = (int) sr; i < len; ++i)
        {
            const double e = out.getSample (0, i) - in.getSample (0, i - lat);
            err += e * e; ref += (double) in.getSample (0, i - lat) * in.getSample (0, i - lat);
        }
        const double snr = 10.0 * std::log10 (ref / (err + 1e-20));
        check (snr > 30.0, "transparente sin cambios, SNR = " + juce::String (snr, 1) + " dB");
    }

    // 2) Tono sobre una nota de 220 Hz con armónicos (como una voz): +12 -> 440, -7 -> ~146.8, +5 -> ~293.7
    for (auto st : { 12.0f, -7.0f, 5.0f })
    {
        juce::AudioBuffer<float> out (1, len);
        mutante::PitchFormantShifter s; s.prepare (sr); s.setParameters (st, 0, false);
        for (int i = 0; i < len; ++i)
        {
            float v = 0.0f;
            for (int k = 1; k <= 10; ++k)
                v += (float) std::sin (2.0 * juce::MathConstants<double>::pi * 220.0 * k * i / sr) / (float) k;
            out.setSample (0, i, s.processSample (0.25f * v));
        }
        const double f = estimateFreqAC (out.getReadPointer (0), (int) sr, 4096, sr);
        const double expected = 220.0 * std::pow (2.0, st / 12.0);
        check (std::abs (f - expected) / expected < 0.01,
               juce::String (st, 0) + " st: " + juce::String (f, 1) + " Hz (esperado " + juce::String (expected, 1) + ")");
    }

    // 2b) Tono puro de 220 Hz subiendo +12 -> 440 Hz
    {
        juce::AudioBuffer<float> out (1, len);
        mutante::PitchFormantShifter s; s.prepare (sr); s.setParameters (12.0f, 0, false);
        for (int i = 0; i < len; ++i)
            out.setSample (0, i, s.processSample (0.4f * (float) std::sin (2.0 * juce::MathConstants<double>::pi * 220.0 * i / sr)));
        const double f = estimateFreq (out.getReadPointer (0), (int) sr, (int) sr, sr);
        check (std::abs (f - 440.0) / 440.0 < 0.01, "tono puro +12 st: " + juce::String (f, 1) + " Hz (esperado 440.0)");
    }

    // 3) Formante: sierra de 150 Hz filtrada, mover formante +6 st debe subir el centroide
    {
        juce::AudioBuffer<float> in (1, len);
        juce::dsp::IIR::Filter<float> bp;
        bp.coefficients = juce::dsp::IIR::Coefficients<float>::makeBandPass (sr, 800.0, 2.0);
        double ph = 0;
        for (int i = 0; i < len; ++i)
        {
            ph += 150.0 / sr; if (ph >= 1) ph -= 1;
            in.setSample (0, i, bp.processSample ((float) (2 * ph - 1)) * 0.5f);
        }
        auto run = [&] (float pitch, float formant, const juce::String& file)
        {
            juce::AudioBuffer<float> out (1, len);
            mutante::PitchFormantShifter s; s.prepare (sr); s.setParameters (pitch, formant, false);
            for (int i = 0; i < len; ++i) out.setSample (0, i, s.processSample (in.getSample (0, i)));
            if (file.isNotEmpty()) writeWav (out, sr, file);
            return out;
        };
        auto base = run (0, 0, "");
        auto up   = run (0, 6, "mutante_formante_mas6.wav");
        auto pUp  = run (7, 0, "mutante_tono_mas7.wav");
        const double c0 = centroid (base.getReadPointer (0), (int) sr, sr);
        const double c1 = centroid (up.getReadPointer (0), (int) sr, sr);
        const double c2 = centroid (pUp.getReadPointer (0), (int) sr, sr);
        check (c1 > c0 * 1.2, "formante +6 sube el centroide: " + juce::String (c0, 0) + " -> " + juce::String (c1, 0) + " Hz");
        const double lvl = rms (pUp.getReadPointer (0), (int) sr, (int) sr) / rms (base.getReadPointer (0), (int) sr, (int) sr);
        check (lvl > 0.75 && lvl < 1.33, "tono +7 mantiene el nivel en sonido armonico: x" + juce::String (lvl, 2));
        check (std::abs (c2 - c0) / c0 < 0.25, "tono +7 conserva el formante: " + juce::String (c0, 0) + " -> " + juce::String (c2, 0) + " Hz");
        const double f2 = estimateFreq (pUp.getReadPointer (0), (int) sr, (int) sr, sr);
        juce::ignoreUnused (f2);
        writeWav (in, sr, "mutante_original.wav");
        for (float st : { -12.0f, -7.0f, -3.0f, 3.0f, 7.0f, 12.0f })
        {
            auto o = run (st, 0, "");
            std::cout << "    nivel " << st << " st: x" << rms (o.getReadPointer (0), (int) sr, (int) sr) / rms (base.getReadPointer (0), (int) sr, (int) sr) << std::endl;
        }
    }

    // 4) Robot: no explota, sale señal
    {
        juce::AudioBuffer<float> out (1, len);
        mutante::PitchFormantShifter s; s.prepare (sr); s.setParameters (0, 0, true);
        for (int i = 0; i < len; ++i)
            out.setSample (0, i, s.processSample (0.4f * (float) std::sin (2.0 * juce::MathConstants<double>::pi * 300.0 * i / sr)));
        const double r = rms (out.getReadPointer (0), (int) sr, (int) sr);
        bool finite = true;
        for (int i = 0; i < len; ++i) finite &= std::isfinite (out.getSample (0, i));
        check (finite && r > 0.01 && r < 1.0, "robot da salida estable, rms " + juce::String (r, 3));
    }
}

static void testBombo (double sr)
{
    std::cout << "Bombo @ " << sr << " Hz" << std::endl;
    const int len = (int) (sr * 2);
    juce::AudioBuffer<float> buf (2, len);
    for (int ch = 0; ch < 2; ++ch)
        for (int i = 0; i < len; ++i) buf.setSample (ch, i, 1.0f);

    bombo::Engine e; e.prepare (sr); e.setParameters (1.0f, 0, 2); // 1/4 a 120 BPM = 0.5 s
    e.process (buf, 0.0, 120.0);

    const int beat = (int) (sr * 0.5);
    const float atStart = buf.getSample (0, beat + (int) (0.005 * sr));
    const float atEnd   = buf.getSample (0, beat + (int) (0.45 * sr));
    check (atStart < 0.05f, "al golpe el volumen baja: " + juce::String (atStart, 3));
    check (atEnd > 0.98f,  "al final del ciclo vuelve: " + juce::String (atEnd, 3));

    float maxJump = 0;
    for (int i = 1; i < len; ++i) maxJump = juce::jmax (maxJump, std::abs (buf.getSample (0, i) - buf.getSample (0, i - 1)));
    check (maxJump < 0.05f, "sin saltos bruscos (clics), salto max " + juce::String (maxJump, 4));

    // curva de prueba con un tono
    juce::AudioBuffer<float> tone (2, len);
    for (int i = 0; i < len; ++i)
        for (int ch = 0; ch < 2; ++ch)
            tone.setSample (ch, i, 0.4f * (float) std::sin (2.0 * juce::MathConstants<double>::pi * 110.0 * i / sr));
    bombo::Engine e2; e2.prepare (sr); e2.setParameters (1.0f, 0, 2);
    e2.process (tone, 0.0, 120.0);
    writeWav (tone, sr, "bombo_tono.wav");

    // Sidechain: un "kick" en 0.3 s y otro en 1.2 s, sin tempo de por medio
    {
        juce::AudioBuffer<float> bass (2, len), sc (2, len);
        sc.clear();
        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < len; ++i) bass.setSample (ch, i, 1.0f);
        for (double t : { 0.3, 1.2 })
        {
            const int s0 = (int) (t * sr);
            for (int i = 0; i < (int) (0.08 * sr); ++i)
            {
                const float v = 0.9f * std::exp (-i / (0.02f * (float) sr)) * (float) std::sin (2.0 * juce::MathConstants<double>::pi * 60.0 * i / sr);
                sc.setSample (0, s0 + i, v); sc.setSample (1, s0 + i, v);
            }
        }
        bombo::Engine e3; e3.prepare (sr); e3.setParameters (1.0f, 0, 2, bombo::Engine::sidechainMode, -24.0f);
        e3.process (bass, 0.0, 120.0, sc.getReadPointer (0), sc.getReadPointer (1));

        const float before = bass.getSample (0, (int) (0.25 * sr));
        const float hit1   = bass.getSample (0, (int) (0.31 * sr));
        const float after1 = bass.getSample (0, (int) (0.9 * sr));
        const float hit2   = bass.getSample (0, (int) (1.21 * sr));
        check (before > 0.99f, "sidechain: sin golpe no baja (" + juce::String (before, 3) + ")");
        check (hit1 < 0.1f && hit2 < 0.1f, "sidechain: baja con cada kick (" + juce::String (hit1, 3) + ", " + juce::String (hit2, 3) + ")");
        check (after1 > 0.99f, "sidechain: vuelve despues del golpe (" + juce::String (after1, 3) + ")");
        check (e3.consumeTrigger(), "sidechain: marca el golpe para la lucecita");
    }
}

static void testVaiven (double sr)
{
    std::cout << "Vaiven @ " << sr << " Hz" << std::endl;
    const int len = (int) (sr * 2);
    juce::AudioBuffer<float> buf (2, len);
    for (int ch = 0; ch < 2; ++ch)
        for (int i = 0; i < len; ++i) buf.setSample (ch, i, 1.0f);

    vaiven::Engine e; e.prepare (sr); e.setParameters (6, 0, 1.0f, 0.0f); // seno 1/4 @120 = 0.5 s
    e.process (buf, 0.0, 120.0);

    const int quarterCycle = (int) (sr * 0.125); // pico a la derecha
    const int threeQuarter = (int) (sr * 0.375); // pico a la izquierda
    check (buf.getSample (0, quarterCycle) < 0.05f && buf.getSample (1, quarterCycle) > 0.95f,
           "a 1/4 del ciclo esta a la derecha: L " + juce::String (buf.getSample (0, quarterCycle), 3)
           + " R " + juce::String (buf.getSample (1, quarterCycle), 3));
    check (buf.getSample (1, threeQuarter) < 0.05f && buf.getSample (0, threeQuarter) > 0.95f,
           "a 3/4 del ciclo esta a la izquierda");

    // cuadrada: sin clics
    juce::AudioBuffer<float> sq (2, len);
    for (int ch = 0; ch < 2; ++ch) for (int i = 0; i < len; ++i) sq.setSample (ch, i, 1.0f);
    vaiven::Engine e2; e2.prepare (sr); e2.setParameters (6, 2, 1.0f, 0.0f);
    e2.process (sq, 0.0, 120.0);
    float maxJump = 0;
    for (int i = 1; i < len; ++i) maxJump = juce::jmax (maxJump, std::abs (sq.getSample (0, i) - sq.getSample (0, i - 1)));
    check (maxJump < 0.02f, "cuadrada suavizada, salto max " + juce::String (maxJump, 4));

    juce::AudioBuffer<float> tone (2, len);
    for (int i = 0; i < len; ++i)
        for (int ch = 0; ch < 2; ++ch)
            tone.setSample (ch, i, 0.3f * (float) std::sin (2.0 * juce::MathConstants<double>::pi * 330.0 * i / sr));
    vaiven::Engine e3; e3.prepare (sr); e3.setParameters (3, 1, 1.0f, 0.0f);
    e3.process (tone, 0.0, 120.0);
    writeWav (tone, sr, "vaiven_tono.wav");
}

int main()
{
    for (double sr : { 44100.0, 48000.0 })
    {
        testBombo (sr);
        testVaiven (sr);
        testMutante (sr);
    }
    std::cout << (failures == 0 ? "\nTODO BIEN" : "\nFALLOS: " + std::to_string (failures)) << std::endl;
    return failures == 0 ? 0 : 1;
}
