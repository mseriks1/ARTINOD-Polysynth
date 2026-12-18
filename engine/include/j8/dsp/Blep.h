#pragma once

#include <array>
#include <cmath>

namespace j8::dsp
{
/**
    Band-limited step (BLEP), ramp (BLAMP) and impulse tables.

    Circuit models in this engine run in continuous time between events. When the circuit makes
    an edge far faster than a sample (a ramp reset, a comparator flip), the edge is placed at its
    exact time and rendered through these tables. The result is the circuit's waveform below
    0.9 x Nyquist, with nothing folded back from above.
*/
struct BlepTables
{
    static constexpr int kHalf = 8; // kernel half-width in samples (latency)
    static constexpr int kRes = 1024; // table points per sample (linear interpolation error < -110 dB)
    static constexpr int kSize = 2 * kHalf * kRes + 1;

    std::array<float, kSize> step {};
    std::array<float, kSize> ramp {};
    std::array<float, kSize> impulse {}; // band-limited unit-area impulse, per sample

    BlepTables()
    {
        // Windowed sinc with cutoff at 0.9 x Nyquist and a Blackman-Harris window, integrated
        // numerically at kRes points per sample.
        constexpr double pi = 3.14159265358979323846;
        constexpr double fc = 0.45; // cycles per sample
        constexpr int n = kSize;
        std::array<double, n> h {};
        double sum = 0.0;
        for (int i = 0; i < n; ++i)
        {
            const double x = (double) (i - kHalf * kRes) / kRes; // samples
            const double sinc = x == 0.0 ? 2.0 * fc : std::sin (2.0 * pi * fc * x) / (pi * x);
            const double w = (double) i / (n - 1);
            const double win = 0.35875 - 0.48829 * std::cos (2.0 * pi * w) + 0.14128 * std::cos (4.0 * pi * w)
                               - 0.01168 * std::cos (6.0 * pi * w);
            h[(size_t) i] = sinc * win;
            sum += h[(size_t) i];
        }
        double acc = 0.0, accRamp = 0.0;
        for (int i = 0; i < n; ++i)
        {
            const double x = (double) (i - kHalf * kRes) / kRes;
            impulse[(size_t) i] = (float) (h[(size_t) i] / sum * kRes);
            acc += h[(size_t) i] / sum;
            const double ideal = x >= 0.0 ? 1.0 : 0.0;
            step[(size_t) i] = (float) (acc - ideal);
            accRamp += (acc - ideal) / kRes; // integral of the step residual = ramp residual
            ramp[(size_t) i] = (float) accRamp;
        }
        // Force the ramp residual to end at exactly zero (removes the tiny integration drift).
        const float drift = ramp[(size_t) n - 1];
        for (int i = 0; i < n; ++i)
            ramp[(size_t) i] -= drift * (float) i / (float) (n - 1);
    }

    static float lookup (const std::array<float, kSize>& t, float x) noexcept
    {
        const float pos = (x + (float) kHalf) * (float) kRes;
        if (pos <= 0.0f || pos >= (float) (kSize - 1))
            return 0.0f;
        const int i = (int) pos;
        const float f = pos - (float) i;
        return t[(size_t) i] + f * (t[(size_t) i + 1] - t[(size_t) i]);
    }

    static const BlepTables& get()
    {
        static const BlepTables tables;
        return tables;
    }
};
} // namespace j8::dsp
