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
