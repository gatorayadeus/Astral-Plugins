#pragma once

// "Steal a mix": analiza una cancion/voz de referencia (tono y tonalidad) para acercar el EQ y la afinacion.

#include "../Common/Galaxy.h"
#include <juce_dsp/juce_dsp.h>
#include <vector>

namespace vomix
{
struct RefResult
{
    bool ok = false;
    float low = 0.0f, mud = 0.0f, pres = 0.0f, air = 0.0f;
    int key = 0, minor = 0;
};

inline RefResult analyseFile (const juce::File& file)
{
    RefResult res;

    juce::AudioFormatManager fm;
    fm.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader (fm.createReaderFor (file));
    if (reader == nullptr)
        return res;

    const double sr = reader->sampleRate;
    const int N = 4096;
    const int total = (int) juce::jmin (reader->lengthInSamples, (juce::int64) (sr * 45.0));
    if (total < N * 2 || sr < 8000.0)
        return res;

    const int chans = (int) juce::jmin (2u, reader->numChannels);
    juce::AudioBuffer<float> buf (chans, total);
    reader->read (&buf, 0, total, 0, true, true);

    std::vector<float> mono ((size_t) total, 0.0f);
    for (int c = 0; c < chans; ++c)
    {
        const float* src = buf.getReadPointer (c);
        for (int i = 0; i < total; ++i)
            mono[(size_t) i] += src[i] / (float) chans;
    }

    juce::dsp::FFT fft (12);
    std::vector<float> window ((size_t) N);
    for (int i = 0; i < N; ++i)
        window[(size_t) i] = 0.5f - 0.5f * std::cos (6.2831853f * (float) i / (float) (N - 1));

    std::vector<float> data ((size_t) N * 2, 0.0f);
    std::vector<double> power ((size_t) N / 2 + 1, 0.0);
    double chroma[12] = {};

    for (int pos = 0; pos + N <= total; pos += N / 2)
    {
        for (int i = 0; i < N; ++i)
            data[(size_t) i] = mono[(size_t) (pos + i)] * window[(size_t) i];
        for (int i = N; i < N * 2; ++i)
            data[(size_t) i] = 0.0f;

        fft.performFrequencyOnlyForwardTransform (data.data());

        for (int k = 1; k <= N / 2; ++k)
        {
            const double m = (double) data[(size_t) k];
            power[(size_t) k] += m * m;

            const double freq = (double) k * sr / (double) N;
            if (freq >= 80.0 && freq <= 1000.0)
            {
                int pc = ((int) std::lround (12.0 * std::log2 (freq / 440.0) + 69.0)) % 12;
                if (pc < 0)
                    pc += 12;
                chroma[pc] += m;
            }
        }
    }

    auto bandDb = [&] (double lo, double hi)
    {
        double sum = 0.0;
        int cnt = 0;
        for (int k = 1; k <= N / 2; ++k)
        {
            const double freq = (double) k * sr / (double) N;
            if (freq >= lo && freq < hi)
            {
                sum += power[(size_t) k];
                ++cnt;
            }
        }
        if (cnt == 0 || sum <= 0.0)
            return -100.0;
        return 10.0 * std::log10 (sum / (double) cnt);
    };

    const double airHi = juce::jmin (16000.0, sr * 0.45);
    const double mid = bandDb (500.0, 2000.0);
    if (mid < -90.0)
        return res;

    auto adjust = [] (double rel, double typical)
    {
        return (float) juce::jlimit (-6.0, 6.0, (rel - typical) * 0.6);
    };

    res.low  = adjust (bandDb (60.0, 200.0) - mid, 2.0);
    res.mud  = adjust (bandDb (200.0, 500.0) - mid, 2.0);
    res.pres = adjust (bandDb (2000.0, 6000.0) - mid, -8.0);
    res.air  = adjust (bandDb (8000.0, airHi) - mid, -22.0);

    // tonalidad: perfiles de Krumhansl
    static const double majP[12] = { 6.35, 2.23, 3.48, 2.33, 4.38, 4.09, 2.52, 5.19, 2.39, 3.66, 2.29, 2.88 };
    static const double minP[12] = { 6.33, 2.68, 3.52, 5.38, 2.60, 3.53, 2.54, 4.75, 3.98, 2.69, 3.34, 3.17 };

    auto corr = [&] (const double* prof, int shift)
    {
        double mx = 0.0, my = 0.0;
        for (int i = 0; i < 12; ++i)
        {
            mx += chroma[(i + shift) % 12];
            my += prof[i];
        }
        mx /= 12.0;
        my /= 12.0;
        double sxy = 0.0, sxx = 0.0, syy = 0.0;
        for (int i = 0; i < 12; ++i)
        {
            const double dx = chroma[(i + shift) % 12] - mx;
            const double dy = prof[i] - my;
            sxy += dx * dy;
            sxx += dx * dx;
            syy += dy * dy;
        }
        return (sxx > 0.0 && syy > 0.0) ? sxy / std::sqrt (sxx * syy) : 0.0;
    };

    double bestC = -2.0;
    for (int k = 0; k < 12; ++k)
    {
        const double cM = corr (majP, k);
        const double cm = corr (minP, k);
        if (cM > bestC) { bestC = cM; res.key = k; res.minor = 0; }
        if (cm > bestC) { bestC = cm; res.key = k; res.minor = 1; }
    }

    res.ok = true;
    return res;
}

} // namespace vomix
