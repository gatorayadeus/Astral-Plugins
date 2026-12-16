#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include <cmath>
#include <vector>

// Bloques de audio compartidos (filtros, cambio de tono, detector de tono, retardos).
namespace astral
{
constexpr float kPi = 3.14159265358979f;
constexpr float kTwoPi = 6.28318530717959f;

inline float dbToGain (float db) { return std::pow (10.0f, db * 0.05f); }
inline float gainToDb (float g)  { return 20.0f * std::log10 (juce::jmax (g, 1.0e-9f)); }
inline float midiToHz (float m)  { return 440.0f * std::pow (2.0f, (m - 69.0f) / 12.0f); }
inline float hzToMidi (float f)  { return 69.0f + 12.0f * std::log2 (juce::jmax (f, 1.0f) / 440.0f); }
inline float msCoef (float ms, double sr)
{
    return 1.0f - std::exp (-1.0f / (juce::jmax (0.01f, ms) * 0.001f * (float) sr));
}

//==============================================================================
// Filtro biquad (formulas RBJ), forma transpuesta II
struct Biquad
{
    float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f, a1 = 0.0f, a2 = 0.0f;
    float z1 = 0.0f, z2 = 0.0f;

    void reset() { z1 = z2 = 0.0f; }

    float process (float x)
    {
        const float y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }

    void setCoefs (float nb0, float nb1, float nb2, float a0, float na1, float na2)
    {
        b0 = nb0 / a0;
        b1 = nb1 / a0;
        b2 = nb2 / a0;
        a1 = na1 / a0;
        a2 = na2 / a0;
    }

    static float clampFreq (float f, double sr) { return juce::jlimit (10.0f, (float) sr * 0.45f, f); }

    void lowShelf (double sr, float f, float gainDb)
    {
        f = clampFreq (f, sr);
        const float A = std::pow (10.0f, gainDb / 40.0f);
        const float w0 = kTwoPi * f / (float) sr, cs = std::cos (w0), sn = std::sin (w0);
        const float alpha = sn * 0.70710678f;
        const float beta = 2.0f * std::sqrt (A) * alpha;
        setCoefs (A * ((A + 1) - (A - 1) * cs + beta),
                  2 * A * ((A - 1) - (A + 1) * cs),
                  A * ((A + 1) - (A - 1) * cs - beta),
                  (A + 1) + (A - 1) * cs + beta,
                  -2 * ((A - 1) + (A + 1) * cs),
                  (A + 1) + (A - 1) * cs - beta);
    }

    void highShelf (double sr, float f, float gainDb)
    {
        f = clampFreq (f, sr);
        const float A = std::pow (10.0f, gainDb / 40.0f);
        const float w0 = kTwoPi * f / (float) sr, cs = std::cos (w0), sn = std::sin (w0);
        const float alpha = sn * 0.70710678f;
        const float beta = 2.0f * std::sqrt (A) * alpha;
        setCoefs (A * ((A + 1) + (A - 1) * cs + beta),
                  -2 * A * ((A - 1) + (A + 1) * cs),
                  A * ((A + 1) + (A - 1) * cs - beta),
                  (A + 1) - (A - 1) * cs + beta,
                  2 * ((A - 1) - (A + 1) * cs),
                  (A + 1) - (A - 1) * cs - beta);
    }

    void peak (double sr, float f, float gainDb, float q)
    {
        f = clampFreq (f, sr);
        const float A = std::pow (10.0f, gainDb / 40.0f);
        const float w0 = kTwoPi * f / (float) sr, cs = std::cos (w0), sn = std::sin (w0);
        const float alpha = sn / (2.0f * q);
        setCoefs (1 + alpha * A, -2 * cs, 1 - alpha * A, 1 + alpha / A, -2 * cs, 1 - alpha / A);
    }

    void lowpass (double sr, float f, float q)
    {
        f = clampFreq (f, sr);
        const float w0 = kTwoPi * f / (float) sr, cs = std::cos (w0), sn = std::sin (w0);
        const float alpha = sn / (2.0f * q);
        setCoefs ((1 - cs) * 0.5f, 1 - cs, (1 - cs) * 0.5f, 1 + alpha, -2 * cs, 1 - alpha);
    }

    void highpass (double sr, float f, float q)
    {
        f = clampFreq (f, sr);
        const float w0 = kTwoPi * f / (float) sr, cs = std::cos (w0), sn = std::sin (w0);
        const float alpha = sn / (2.0f * q);
        setCoefs ((1 + cs) * 0.5f, -(1 + cs), (1 + cs) * 0.5f, 1 + alpha, -2 * cs, 1 - alpha);
    }

    void bandpass (double sr, float f, float q)
    {
        f = clampFreq (f, sr);
        const float w0 = kTwoPi * f / (float) sr, cs = std::cos (w0), sn = std::sin (w0);
        const float alpha = sn / (2.0f * q);
        setCoefs (alpha, 0.0f, -alpha, 1 + alpha, -2 * cs, 1 - alpha);
    }
};

//==============================================================================
// Linea de retardo con lectura interpolada. read(0) = la muestra mas reciente.
struct DelayLine
{
    std::vector<float> buf;
    int size = 0;
    int w = 0;

    void prepare (int maxSamples)
    {
        size = juce::jmax (8, maxSamples + 4);
        buf.assign ((size_t) size, 0.0f);
        w = 0;
    }

    void push (float x)
    {
        buf[(size_t) w] = x;
        if (++w >= size)
            w = 0;
    }

    float read (float delay) const
    {
        delay = juce::jlimit (0.0f, (float) (size - 3), delay);
        float rp = (float) (w - 1) - delay;
        while (rp < 0.0f)
            rp += (float) size;
        int i0 = (int) rp;
        if (i0 >= size)
            i0 = 0;
        const float fr = rp - (float) i0;
        const int i1 = (i0 + 1 >= size) ? 0 : i0 + 1;
        return buf[(size_t) i0] * (1.0f - fr) + buf[(size_t) i1] * fr;
    }
};

//==============================================================================
// Cambio de tono con dos lecturas cruzadas (ventana de Hann)
class PitchShifter
{
public:
    void prepare (int maxWindowSamples)
    {
        size = juce::jmax (16, maxWindowSamples + 8);
        buf.assign ((size_t) size, 0.0f);
        w = 0;
        phase = 0.0f;
    }

    float process (float in, float ratio, float winSamples)
    {
        winSamples = juce::jlimit (8.0f, (float) (size - 4), winSamples);
        buf[(size_t) w] = in;

        phase += (1.0f - ratio) / winSamples;
        phase -= std::floor (phase);
        float p2 = phase + 0.5f;
        p2 -= std::floor (p2);

        const float s1 = std::sin (kPi * phase);
        const float s2 = std::sin (kPi * p2);
        const float out = read (phase * winSamples) * s1 * s1 + read (p2 * winSamples) * s2 * s2;

        if (++w >= size)
            w = 0;
        return out;
    }

private:
    float read (float delay) const
    {
        float rp = (float) w - delay;
        while (rp < 0.0f)
            rp += (float) size;
        int i0 = (int) rp;
        if (i0 >= size)
            i0 = 0;
        const float fr = rp - (float) i0;
        const int i1 = (i0 + 1 >= size) ? 0 : i0 + 1;
        return buf[(size_t) i0] * (1.0f - fr) + buf[(size_t) i1] * fr;
    }

    std::vector<float> buf;
    int size = 16;
    int w = 0;
    float phase = 0.0f;
};

//==============================================================================
// Detector de tono (algoritmo YIN simplificado)
class PitchDetector
{
public:
    void prepare (double sr)
    {
        decim = juce::jmax (1, (int) std::round (sr / 12000.0));
        dsr = (float) (sr / (double) decim);
        ring.assign ((size_t) kSize, 0.0f);
        frame.assign ((size_t) kSize, 0.0f);
        diff.assign ((size_t) kSize, 0.0f);
        cmnd.assign ((size_t) kSize, 0.0f);
        wp = 0;
        acc = 0.0f;
        cnt = 0;
        hopCount = 0;
        freq = 0.0f;
    }

    // devuelve true cuando hay una nueva estimacion
    bool push (float x)
    {
        acc += x;
        if (++cnt < decim)
            return false;

        ring[(size_t) wp] = acc / (float) decim;
        acc = 0.0f;
        cnt = 0;
        if (++wp >= kSize)
            wp = 0;

        if (++hopCount < kHop)
            return false;
        hopCount = 0;
        analyse();
        return true;
    }

    float getFrequency() const { return freq; }

private:
    static constexpr int kSize = 1024;
    static constexpr int kHop = 256;
    static constexpr int kWin = 384;

    void analyse()
    {
        const int maxLag = juce::jmin (kSize - kWin - 1, (int) (dsr / 70.0f));
        const int minLag = juce::jmax (2, (int) (dsr / 1000.0f));
        const int total = kWin + maxLag;

        int idx = wp - total;
        if (idx < 0)
            idx += kSize;

        float energy = 0.0f;
        for (int i = 0; i < total; ++i)
        {
            const float v = ring[(size_t) idx];
            frame[(size_t) i] = v;
            if (i < kWin)
                energy += v * v;
            if (++idx >= kSize)
                idx = 0;
        }

        if (energy / (float) kWin < 1.0e-6f)
        {
            freq = 0.0f;
            return;
        }

        for (int tau = 1; tau <= maxLag; ++tau)
        {
            float sum = 0.0f;
            for (int j = 0; j < kWin; ++j)
            {
                const float d = frame[(size_t) j] - frame[(size_t) (j + tau)];
                sum += d * d;
            }
            diff[(size_t) tau] = sum;
        }

        cmnd[0] = 1.0f;
        float running = 0.0f;
        for (int tau = 1; tau <= maxLag; ++tau)
        {
            running += diff[(size_t) tau];
            cmnd[(size_t) tau] = running > 0.0f ? diff[(size_t) tau] * (float) tau / running : 1.0f;
        }

        int best = -1;
        for (int t = minLag; t < maxLag; ++t)
        {
            if (cmnd[(size_t) t] < 0.15f)
            {
                while (t + 1 <= maxLag && cmnd[(size_t) (t + 1)] < cmnd[(size_t) t])
                    ++t;
                best = t;
                break;
            }
        }

        if (best < 0)
        {
            freq = 0.0f;
            return;
        }

        float tauF = (float) best;
        if (best > 1 && best < maxLag)
        {
            const float s0 = cmnd[(size_t) (best - 1)];
            const float s1 = cmnd[(size_t) best];
            const float s2 = cmnd[(size_t) (best + 1)];
            const float den = s0 + s2 - 2.0f * s1;
            if (std::abs (den) > 1.0e-9f)
                tauF += 0.5f * (s0 - s2) / den;
        }

        const float f = dsr / tauF;
        freq = (f > 60.0f && f < 1200.0f) ? f : 0.0f;
    }

    std::vector<float> ring, frame, diff, cmnd;
    int decim = 1, wp = 0, cnt = 0, hopCount = 0;
    float dsr = 12000.0f, acc = 0.0f, freq = 0.0f;
};

//==============================================================================
// Escalas y armonia
inline const int* scaleTable (bool minor)
{
    static const int maj[7] = { 0, 2, 4, 5, 7, 9, 11 };
    static const int mn[7]  = { 0, 2, 3, 5, 7, 8, 10 };
    return minor ? mn : maj;
}

// scaleType: 0 cromatica, 1 mayor, 2 menor
inline float snapToScale (float midi, int key, int scaleType)
{
    if (scaleType <= 0)
        return std::round (midi);

    const int* sc = scaleTable (scaleType == 2);
    const float rel = midi - (float) key;
    const float oct = std::floor (rel / 12.0f);
    const float within = rel - oct * 12.0f;

    float best = 0.0f, bd = 1.0e9f;
    for (int d = 0; d < 8; ++d)
    {
        const float n = d < 7 ? (float) sc[d] : 12.0f;
        const float dist = std::abs (within - n);
        if (dist < bd)
        {
            bd = dist;
            best = n;
        }
    }
    return (float) key + oct * 12.0f + best;
}

// semitonos que hay que desplazar la nota cantada para armonizarla "degreeOffset" grados dentro de la escala
inline float harmonyShift (float midi, int key, int minor, int degreeOffset)
{
    const int* sc = scaleTable (minor != 0);
    const float rel = midi - (float) key;
    const int oct = (int) std::floor (rel / 12.0f);
    const float within = rel - 12.0f * (float) oct;

    int best = 0;
    float bd = 1.0e9f;
    for (int d = 0; d < 7; ++d)
    {
        const float dist = std::abs (within - (float) sc[d]);
        if (dist < bd)
        {
            bd = dist;
            best = d;
        }
    }

    const int target = best + degreeOffset;
    const int tOct = oct + (int) std::floor ((float) target / 7.0f);
    const int idx = ((target % 7) + 7) % 7;
    const float tm = (float) key + 12.0f * (float) tOct + (float) sc[idx];
    return tm - midi;
}

// semitonos de un grado de la escala (relativo a la tonica)
inline float degreeToSemis (int degree, int minor)
{
    const int* sc = scaleTable (minor != 0);
    const int d = ((degree % 7) + 7) % 7;
    const int oct = (degree - d) / 7;
    return (float) (sc[d] + 12 * oct);
}

} // namespace astral
