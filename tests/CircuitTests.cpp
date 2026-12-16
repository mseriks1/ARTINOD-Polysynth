#include "artinod/Circuit.h"
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <cmath>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

using namespace artinod::circuit;
using Catch::Matchers::WithinAbs;

namespace
{
constexpr double kSr = 96000.0; // the voice runs 2x oversampled at 48 kHz

/** Small-signal gain of the 4-pole output at freq, measured with a 10 mV sine. */
double gainDb (double freq, float k)
{
    Ir3109 vcf;
    vcf.prepare (static_cast<float> (kSr));
    const int n = static_cast<int> (kSr * 0.8);
    const double a = 0.01;
    double sumI = 0.0, sumQ = 0.0;
    int count = 0;
    for (int i = 0; i < n; ++i)
    {
        const double ph = 2.0 * M_PI * freq * i / kSr;
        const float y = vcf.process (static_cast<float> (a * std::sin (ph)), 1000.0f, k, Ir3109::Output::Pole4);
        if (i >= n / 2)
        {
            sumI += y * std::sin (ph);
            sumQ += y * std::cos (ph);
            ++count;
        }
    }
    return 20.0 * std::log10 (2.0 * std::hypot (sumI, sumQ) / count / a);
}

struct Ref
{
    float k;
    double freq, db;
};

std::vector<Ref> loadRefs()
{
    std::vector<Ref> refs;
    std::ifstream in (POLY_TEST_DATA_DIR "/vcf_ac_spice.csv");
    std::string line;
    while (std::getline (in, line))
    {
        if (line.empty() || line[0] == '#')
            continue;
        std::stringstream ss (line);
        Ref r {};
        char c;
        ss >> r.k >> c >> r.freq >> c >> r.db;
        refs.push_back (r);
    }
    return refs;
}
} // namespace

TEST_CASE ("IR3109 model matches the SPICE simulation of the module board VCF", "[circuit]")
{
    const auto refs = loadRefs();
    REQUIRE (refs.size() == 40);
    for (const auto& r : refs)
    {
        // Bilinear warping moves the resonant peak by about 0.2 %; on the steep flanks of the
        // near-oscillating peak (k 3.8, 0.8-1.2 kHz) that is up to 0.7 dB. Elsewhere 0.4 dB.
        const bool steepPeak = r.k > 3.5f && r.freq >= 800.0 && r.freq <= 1200.0;
        INFO ("k=" << r.k << " f=" << r.freq);
        CHECK_THAT (gainDb (r.freq, r.k), WithinAbs (r.db, steepPeak ? 1.0 : 0.4));
    }
}

TEST_CASE ("IR3109 input stage gain is 68k/150k", "[circuit]")
{
    CHECK_THAT (gainDb (40.0, 0.0f), WithinAbs (20.0 * std::log10 (68.0 / 150.0), 0.05));
}

TEST_CASE ("IR3109 self-oscillates with the amplitude set by the resonance OTA", "[circuit]")
{
    // SPICE (spice/vcf.cir, kres 4.5, fc 1 kHz): 2.37 V peak at pin 15, 904 Hz.
    Ir3109 vcf;
    vcf.prepare (static_cast<float> (kSr));
    const int n = static_cast<int> (kSr * 0.1);
    float peak = 0.0f;
    for (int i = 0; i < n; ++i)
    {
        const float y = vcf.process (i == 0 ? 0.1f : 0.0f, 1000.0f, 4.5f, Ir3109::Output::Pole4);
        if (i > n / 2)
            peak = std::max (peak, std::abs (y));
    }
    CHECK_THAT (peak, WithinAbs (2.37, 0.12));
}

TEST_CASE ("Source mixer gives 10 Vpp at TP4A for a full-level square", "[circuit]")
{
    const float lo = SourceMixer::process (0.0f, 1.0f, 0.0f, 0.0f);
    const float hi = SourceMixer::process (10.0f, 1.0f, 0.0f, 0.0f);
    CHECK_THAT (std::abs (hi - lo), WithinAbs (10.0, 1.0e-3));
    // The OTA bends a 0..10 V ramp: the midpoint is well above half of the top.
    const float mid = SourceMixer::process (5.0f, 1.0f, 0.0f, 0.0f);
    CHECK (std::abs (mid) > 0.55f * std::abs (hi));
}

TEST_CASE ("VCA gives 3 Vpp at OUT A for the calibration square", "[circuit]")
{
    const float in = 0.5f * 10.0f * Ir3109::kInGain; // 10 Vpp square through an open filter, AC coupled
    CHECK_THAT (OtaVca::process (in, 1.0f) - OtaVca::process (-in, 1.0f), WithinAbs (3.0, 1.0e-3));
}
