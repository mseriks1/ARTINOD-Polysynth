#include "TestHelpers.h"

#include <artinod/Analog.h>
#include <artinod/Synth.h>
#include <catch2/catch_test_macros.hpp>

using namespace artinod;
using namespace testhelpers;

TEST_CASE ("Drift stays within a few cents and moves slowly", "[analog]")
{
    Drift d;
    d.prepare (96000.0f, 42u);
    float lo = 1e9f, hi = -1e9f;
    for (int i = 0; i < 96000 * 10; ++i)
    {
        const float c = d.process (1.0f);
        lo = std::min (lo, c);
        hi = std::max (hi, c);
    }
    REQUIRE (hi < 6.0f);
    REQUIRE (lo > -6.0f);
    REQUIRE (hi - lo > 1.0f); // it does move
}

TEST_CASE ("Tolerances are fixed per voice and vanish at amount 0", "[analog]")
{
    const auto a = VoiceTolerance::make (3u, 1.0f);
    const auto b = VoiceTolerance::make (3u, 1.0f);
    const auto c = VoiceTolerance::make (4u, 1.0f);
    const auto ideal = VoiceTolerance::make (3u, 0.0f);
    REQUIRE (a.vco1Cents == b.vco1Cents);
    REQUIRE (a.vco1Cents != c.vco1Cents);
    REQUIRE (ideal.vco1Cents == 0.0f);
    REQUIRE (ideal.envTimeScale == 1.0f);
}

TEST_CASE ("Half-band decimator passes the audio band and blocks images", "[analog]")
{
    auto gainAt = [] (float hz) {
        HalfbandDecimator dec;
        const float sr2 = 96000.0f;
        std::vector<float> out;
        for (int i = 0; i < 48000; ++i)
        {
            const float a = std::sin (kTwoPi * hz * (float) (2 * i) / sr2);
            const float b = std::sin (kTwoPi * hz * (float) (2 * i + 1) / sr2);
            out.push_back (dec.process (a, b));
        }
        return rms (out, 1000) * std::sqrt (2.0);
    };
    REQUIRE (std::abs (gainAt (1000.0f) - 1.0) < 0.01);
    REQUIRE (std::abs (gainAt (16000.0f) - 1.0) < 0.05);
    REQUIRE (gainAt (40000.0f) < 0.01); // would fold to 8 kHz
}

TEST_CASE ("Synth with oversampling plays A4 in tune", "[analog]")
{
    Synth s;
    s.prepare (48000.0f);
    s.getUpper().setAnalogAmount (0.0f);
    VoiceParams p;
    p.sourceMix = 0.0f;
    p.vco1Wave = Vco::Wave::Triangle;
    p.cutoff = 1.0f;
    p.vcfEnvMod = 0.0f;
    s.noteOn (69);
    std::vector<float> out;
    for (int i = 0; i < 48000; ++i)
        out.push_back (s.process (p, p, {}, {}));
    REQUIRE (std::abs (cents (estimateFrequency ({ out.begin() + 4800, out.end() }, 48000.0), 440.0)) < 2.0);
}
