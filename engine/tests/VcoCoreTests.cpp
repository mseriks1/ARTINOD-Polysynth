// VCO core against the transistor-level SPICE simulation of the same circuit (spice/vco/vco1.cir,
// run with jfet=J2N4393; table in docs/circuits/vco-core.md).
#include <j8/hw/VcoCore.h>

#include <catch2/catch_test_macros.hpp>
#include <cmath>
#include <vector>

using j8::hw::VcoCore;

namespace
{
/** Mean period in seconds, from the reset times after the summer has settled. */
double measurePeriod (double kcv, double sr = 96000.0)
{
    VcoCore v;
    v.prepare (sr);
    v.settle (kcv);
    std::vector<double> resets;
    const int n = (int) (0.2 * sr);
    for (int i = 0; i < n; ++i)
    {
        v.process (kcv);
        if (v.didReset())
            resets.push_back ((double) (i + 1) - v.resetFraction());
    }
    if (resets.size() < 3)
        return 0.0;
    return (resets.back() - resets[1]) / (double) (resets.size() - 2) / sr;
}

double centsBetween (double a, double b) { return 1200.0 * std::log2 (a / b); }
} // namespace

TEST_CASE ("VCO core period matches the SPICE simulation of the circuit", "[engine][vco]")
{
    struct Ref
    {
        double kcv, periodUs;
    };
    // Steady-state periods from spice/vco (last period of a 3 ms run, VR2A 1k, VR3A 2.5k).
    const Ref refs[] = { { 0.0, 991.782 }, { 1.0, 497.279 }, { 2.0, 248.908 }, { 3.0, 124.169 }, { 4.0, 61.510 } };
    for (const auto& r : refs)
    {
        const double p = measurePeriod (r.kcv) * 1e6;
        INFO ("kcv " << r.kcv << " V: model " << p << " us, SPICE " << r.periodUs << " us");
        CHECK (std::abs (centsBetween (r.periodUs, p)) < 2.0);
    }
}

TEST_CASE ("VCO core tracks 1 V/oct within the circuit's own error", "[engine][vco]")
{
    const double p0 = measurePeriod (1.0), p1 = measurePeriod (2.0);
    CHECK (std::abs (centsBetween (p0, 2.0 * p1)) < 10.0);
}

TEST_CASE ("VCO core ramp spans the comparator window", "[engine][vco]")
{
    // The ramp runs from the restart level to the comparator threshold, so its mean is the
    // midpoint. Peaks include the band-limited edge's ringing, which only needs to stay bounded.
    VcoCore v;
    v.prepare (96000.0);
    v.settle (0.0);
    double lo = 1e9, hi = -1e9, sum = 0.0;
    int n = 0;
    for (int i = 0; i < 96000 * 2; ++i)
    {
        const double y = v.process (0.0);
        if (i > 96000)
        {
            lo = std::min (lo, y);
            hi = std::max (hi, y);
            sum += y;
            ++n;
        }
    }
    const auto& p = v.getParts();
    CHECK (std::abs (sum / n - 0.5 * (p.rampBottom + p.threshold())) < 0.05);
    CHECK (lo > -0.5);
    CHECK (hi < 11.0);
}

#include <chrono>

TEST_CASE ("Sixteen voices of VCO cores run far faster than real time", "[engine][perf]")
{
    // 16 voices x 2 VCOs at the internal rate (2 x 48 kHz) for one second of audio.
    constexpr int kCores = 32;
    constexpr double sr = 96000.0;
    std::vector<VcoCore> cores (kCores);
    for (int i = 0; i < kCores; ++i)
    {
        cores[(size_t) i].prepare (sr);
        cores[(size_t) i].settle (0.1 * i);
    }
    double sink = 0.0;
    const auto t0 = std::chrono::steady_clock::now();
    for (int n = 0; n < (int) sr; ++n)
        for (int i = 0; i < kCores; ++i)
            sink += cores[(size_t) i].process (0.1 * i + 1e-6 * (n & 1023));
    const double sec = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
    INFO ("32 VCO cores, 1 s of audio: " << sec * 1000.0 << " ms (" << sink << ")");
    CHECK (sec < 0.10); // < 10 % of one core, leaving room for the rest of the voice
}
