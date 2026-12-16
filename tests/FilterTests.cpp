#include "TestHelpers.h"

#include <artinod/Filters.h>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

using namespace artinod;
using namespace testhelpers;

static double sineGain (OtaLadder& f, float sr, float hz, float cutoff, float res)
{
    f.reset();
    std::vector<float> out (24000);
    for (size_t i = 0; i < out.size(); ++i)
        out[i] = f.process (0.05f * std::sin (kTwoPi * hz * (float) i / sr), cutoff, res);
    return rms (out, 12000) / (0.05 / std::sqrt (2.0));
}

TEST_CASE ("Ladder passes the band below cutoff and attenuates above it", "[vcf]")
{
    const float sr = 48000.0f;
    OtaLadder f;
    f.prepare (sr);

    f.setSlope (OtaLadder::Slope::dB24);
    REQUIRE (sineGain (f, sr, 100.0f, 2000.0f, 0.0f) > 0.9);
    const double g24 = sineGain (f, sr, 8000.0f, 1000.0f, 0.0f);
    REQUIRE (g24 < 0.001); // three octaves above cutoff: about -72 dB

    f.setSlope (OtaLadder::Slope::dB12);
    const double g12 = sineGain (f, sr, 8000.0f, 1000.0f, 0.0f);
    REQUIRE (g12 > g24 * 10.0);
    REQUIRE (g12 < 0.03); // about -36 dB
}

TEST_CASE ("Ladder self-oscillates near the cutoff frequency at full resonance", "[vcf]")
{
    const float sr = 48000.0f;
    const float cutoff = GENERATE (220.0f, 880.0f, 2000.0f);
    OtaLadder f;
    f.prepare (sr);
    f.setSlope (OtaLadder::Slope::dB24);

    std::vector<float> out (48000);
    for (size_t i = 0; i < out.size(); ++i)
        out[i] = f.process (i == 0 ? 0.1f : 0.0f, cutoff, 1.0f);

    REQUIRE (rms (out, 24000) > 0.05);
    // Within a quarter tone; key-follow calibration will tighten this.
    REQUIRE (std::abs (cents (estimateFrequency ({ out.begin() + 24000, out.end() }, sr), cutoff)) < 50.0);
}

TEST_CASE ("HPF at zero is transparent and removes lows when raised", "[hpf]")
{
    const float sr = 48000.0f;
    HighPass6 h;
    h.prepare (sr);
    REQUIRE (h.process (0.5f, 0.0f) == 0.5f);

    std::vector<float> out (24000);
    for (size_t i = 0; i < out.size(); ++i)
        out[i] = h.process (std::sin (kTwoPi * 50.0f * (float) i / sr), 1.0f);
    REQUIRE (rms (out, 12000) < 0.05);
}
