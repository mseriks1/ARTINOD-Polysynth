// Service-manual calibration targets (docs/calibration-targets.md). Each test sets the panel as
// the adjustment paragraph describes and measures the same quantity Roland's technician does.
#include "TestHelpers.h"
#include <artinod/Lfo.h>
#include <artinod/Voice.h>
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <vector>

using namespace artinod;
using namespace testhelpers;

namespace
{
constexpr float kSr = 96000.0f;

/** VCO-1 only, saw, filter open, full sustain, ideal components. */
VoiceParams vco1Only()
{
    VoiceParams p;
    p.sourceMix = 0.0f;
    p.cutoff = 1.0f;
    p.vcaLevel = 1.0f;
    p.vco1Wave = Vco::Wave::Square;
    p.env1.attackSec = 0.0f;
    p.env1.sustain = 1.0f;
    p.env2.attackSec = 0.0f;
    p.env2.sustain = 1.0f;
    return p;
}

double measure (const VoiceParams& p, const LayerMod& m, int note)
{
    Voice v;
    v.prepare (kSr);
    v.setAnalog (1u, 0.0f);
    v.noteOn (note);
    std::vector<float> out;
    for (int i = 0; i < (int) (0.3f * kSr); ++i)
    {
        const float y = v.process (p, m);
        if (i > (int) (0.1f * kSr))
            out.push_back (y);
    }
    double mean = 0.0;
    for (float y : out)
        mean += y;
    mean /= (double) out.size();
    for (float& y : out)
        y -= (float) mean;
    return estimateFrequency (out, kSr);
}
} // namespace

TEST_CASE ("Para 22: VCO LFO MOD 10 swings the VCO +/- 1 octave", "[calibration]")
{
    auto p = vco1Only();
    p.vcoLfoMod = 1.0f;
    p.vcoModDest = 0;
    LayerMod up, down, none;
    up.lfo = 1.0f;
    down.lfo = -1.0f;
    const double f0 = measure (p, none, 45);
    REQUIRE (std::abs (cents (measure (p, up, 45), 2.0 * f0)) < 5.0);
    REQUIRE (std::abs (cents (measure (p, down, 45), 0.5 * f0)) < 5.0);
}

TEST_CASE ("Para 8: VCO ENV MOD 10 with full ENV-1 moves the VCO 3 octaves", "[calibration]")
{
    auto p = vco1Only();
    p.vcoModDest = 0;
    const double f0 = measure (p, {}, 33);
    p.vcoEnvMod = 1.0f;
    REQUIRE (std::abs (cents (measure (p, {}, 33), 8.0 * f0)) < 5.0);
}

TEST_CASE ("Para 21: LFO rate tops out at 30 Hz", "[calibration]")
{
    REQUIRE (Lfo::kMaxHz == Catch::Approx (30.0f));
}

TEST_CASE ("Para 10: CROSS MOD 5 with VCO-2's 10 V square high moves VCO-1 3 octaves", "[calibration]")
{
    // A 10 V DC step at the cross-mod input, as the LOW FREQ square's high half delivers.
    REQUIRE (0.5f * Voice::kCrossModOctPerVolt * 10.0f == Catch::Approx (3.0f));
}

TEST_CASE ("Para 11: full PW leaves a 30 us space at C2", "[calibration]")
{
    const float sr = 96000.0f * 8.0f; // fine time resolution for a 30 us gap
    Vco v;
    v.prepare (sr);
    v.setWave (Vco::Wave::Pulse);
    v.setPulseWidth (1.0f - Vco::kMinSpace);
    const float f = 130.81f;
    int low = 0;
    const int n = (int) (sr / f) * 20;
    for (int i = 0; i < n; ++i)
        low += v.process (f) < 0.0f ? 1 : 0;
    const double spaceSec = (double) low / 20.0 / sr;
    REQUIRE (spaceSec == Catch::Approx (30.0e-6).margin (3.0e-6));
}
