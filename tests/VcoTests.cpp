#include "TestHelpers.h"

#include <artinod/Vco.h>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

using namespace artinod;
using namespace testhelpers;

static std::vector<float> render (Vco& v, float hz, int n)
{
    std::vector<float> out ((size_t) n);
    for (auto& s : out)
        s = v.process (hz);
    return out;
}

TEST_CASE ("VCO runs in tune for every wave", "[vco]")
{
    const float sr = 48000.0f;
    const auto wave = GENERATE (Vco::Wave::Saw, Vco::Wave::Square, Vco::Wave::Triangle, Vco::Wave::Sine);
    const float hz = GENERATE (55.0f, 440.0f, 1760.0f);

    Vco v;
    v.prepare (sr);
    v.reset (0.25f);
    v.setWave (wave);
    const auto out = render (v, hz, (int) sr);
    REQUIRE (std::abs (cents (estimateFrequency (out, sr), hz)) < 1.0);
}

TEST_CASE ("VCO output stays bounded", "[vco]")
{
    Vco v;
    v.prepare (48000.0f);
    for (auto wave : { Vco::Wave::Saw, Vco::Wave::Pulse, Vco::Wave::Triangle, Vco::Wave::Sine, Vco::Wave::Noise })
    {
        v.setWave (wave);
        v.setPulseWidth (0.1f);
        for (float s : render (v, 3000.0f, 48000))
            REQUIRE (std::abs (s) <= 1.6f);
    }
}

TEST_CASE ("Hard sync locks the slave to the master's period", "[vco]")
{
    const float sr = 48000.0f;
    Vco master, slave;
    master.prepare (sr);
    slave.prepare (sr);
    master.setWave (Vco::Wave::Saw);
    slave.setWave (Vco::Wave::Saw);

    std::vector<float> out (48000);
    for (auto& s : out)
    {
        master.process (220.0f);
        s = slave.process (517.0f, master.wrapped(), master.wrapFraction());
    }

    // The synced waveform repeats every master period: compare two consecutive periods.
    const size_t period = (size_t) std::lround (sr / 220.0f * 10.0f); // 10 periods is an integer-ish span
    double diff = 0.0;
    for (size_t i = 10000; i < 10000 + 2000; ++i)
        diff += std::abs (out[i] - out[i + period]);
    REQUIRE (diff / 2000.0 < 0.05);
}

namespace
{
/** Level of the strongest spectral line that is not a harmonic of f, relative to the fundamental (dB). */
double worstAliasDb (Vco::Wave wave, float f, float sr)
{
    Vco v;
    v.prepare (sr);
    v.setWave (wave);
    const int n = 1 << 15;
    std::vector<float> x;
    for (int i = 0; i < n + 64; ++i)
    {
        const float y = v.process (f);
        if (i >= 64)
            x.push_back (y);
    }
    // Hann-windowed DFT at bins we care about (slow but fine for a test).
    auto mag = [&] (double hz)
    {
        double re = 0.0, im = 0.0;
        for (int i = 0; i < n; ++i)
        {
            const double w = 0.5 - 0.5 * std::cos (2.0 * 3.141592653589793 * i / (n - 1));
            const double ph = 2.0 * 3.141592653589793 * hz * i / sr;
            re += w * x[(size_t) i] * std::cos (ph);
            im -= w * x[(size_t) i] * std::sin (ph);
        }
        return std::sqrt (re * re + im * im);
    };
    const double fund = mag (f);
    double worst = 0.0;
    // Aliases of harmonics k*f folded around fs: |k*f - m*fs| below 20 kHz.
    for (int k = 1; k < 200; ++k)
    {
        double a = std::fmod ((double) k * f, (double) sr);
        if (a > sr / 2)
            a = sr - a;
        const double h = a / f;
        if (k * f < sr / 2 || a > 20000.0 || std::abs (h - std::round (h)) < 0.05)
            continue;
        worst = std::max (worst, mag (a));
    }
    return 20.0 * std::log10 (worst / fund + 1e-12);
}
} // namespace

TEST_CASE ("Saw and pulse aliases stay far below the fundamental at high notes", "[vco]")
{
    // C7 at the voice's internal rate (2x oversampling of 48 kHz).
    REQUIRE (worstAliasDb (Vco::Wave::Saw, 2093.0f, 96000.0f) < -90.0);
    REQUIRE (worstAliasDb (Vco::Wave::Square, 2093.0f, 96000.0f) < -70.0);
    REQUIRE (worstAliasDb (Vco::Wave::Triangle, 2093.0f, 96000.0f) < -90.0);
}
