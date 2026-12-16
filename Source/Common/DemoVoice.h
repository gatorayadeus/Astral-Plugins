#pragma once

#include <cmath>
#include <vector>

// Voz sintetica de prueba (4 silabas): se usa para las imagenes del instalador y para las pruebas automaticas.
inline std::vector<float> makeDemoVoice (double sr)
{
    std::vector<float> v ((size_t) (2.4 * sr), 0.0f);
    struct Syl { double t0, dur, f0; };
    const Syl syls[] = { { 0.35, 0.32, 180.0 }, { 0.78, 0.28, 210.0 }, { 1.20, 0.40, 170.0 }, { 1.75, 0.35, 195.0 } };

    for (const auto& s : syls)
    {
        const size_t i0 = (size_t) (s.t0 * sr);
        const size_t i1 = (size_t) ((s.t0 + s.dur) * sr);
        for (size_t i = i0; i < i1 && i < v.size(); ++i)
        {
            const double t = (double) i / sr - s.t0;
            const double env = std::pow (std::sin (3.14159265358979 * t / s.dur), 1.5);
            double x = 0.0;
            for (int h = 1; h <= 8; ++h)
                x += std::sin (6.28318530717959 * s.f0 * (double) h * t) / (double) h;
            v[i] = (float) (0.45 * env * x);
        }
    }
    return v;
}
