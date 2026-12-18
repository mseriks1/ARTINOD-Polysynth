#pragma once

#include "../dsp/Blep.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace j8::hw
{
/** Thermal voltage kT/q at a temperature in degrees Celsius. */
inline double thermalVoltage (double celsius) noexcept
{
    constexpr double k = 1.380649e-23, q = 1.602176634e-19;
    return k * (celsius + 273.15) / q;
}

/**
    Component values of one VCO core, named as on the module board schematic (voice A, VCO-1;
    service manual PDF page 15). Values marked SPICE are properties of the whole circuit taken
    from the transistor-level simulation in spice/vco, because no closed form gives them.
*/
struct VcoCoreParts
{
    // CV summer IC1A: inverting, feedback R6A + VR2A (WIDTH trim) in parallel with C1A.
    double R46A = 100e3; // KCV input
    double R98A = 100e3; // VCO modulator input
    double R4A = 220e3;  // cross-mod / bend input
    double R3 = 100e3;   // tune input
    double R5A = 820e3;  // linearity feedback from the tail-current node
    double R6A = 19e3;
    double VR2A = 1e3;   // WIDTH trimmer setting
    double C1A = 10e-9;

    // Divider into the expo pair base: R7A over (R13 + R15) || R14.
    double R7A = 10e3, R13 = 390.0, R15 = 1e3, R14 = 3.3e3;

    // Exponential converter IC2 (CA3046 pair), reference current set by R9A from +15 V into the
    // servo IC1A-B, which holds the reference collector at 0 V.
    double R9A = 470e3, Vplus = 15.0;
    double transistorRe = 2.0, transistorRb = 300.0, transistorBf = 110.0; // CA3046 (models.lib)

    // Tail current returns through TR1A and R10A + VR3A (LINEARITY trim) to -15 V.
    double R10A = 2.2e3, VR3A = 2.5e3, Vminus = -15.0;

    // Integrator IC3A: C6A (polystyrene) in series with R17A in the feedback path.
    double C6A = 1e-9, R17A = 270.0;

    // Reset comparator IC4A: threshold from +13 V through R19A / R20A.
    double Vref = 13.0, R19A = 3e3, R20A = 10e3;

    // Reset (TR2A NF510 + IC4A TL080 + C8A 15 pF), SPICE. The linear ramp restarts from
    // rampBottom (extrapolated; the output dips briefly to 0.59 V during recovery). The time lost
    // per reset grows with the ramp's slope as the comparator's response and the JFET discharge
    // overlap: deadMax * (1 - exp(-slope / deadSlope)), slope in V/us. Fitted to the SPICE sweep
    // to within 0.02 us from 0.01 to 0.15 V/us.
    double rampBottom = 0.675;
    double deadMaxSec = 0.27e-6;
    double deadSlopeVPerUs = 0.028;
    double resetPulseSec = 0.28e-6; // comparator high time; only sets where the fall is centred

    double temperatureC = 27.0; // SPICE's default, for the reference comparison

    double threshold() const noexcept { return Vref * R20A / (R19A + R20A); }
    double feedbackR() const noexcept { return R6A + VR2A; }
    double divider() const noexcept
    {
        const double rp = (R13 + R15) * R14 / (R13 + R15 + R14);
        return rp / (R7A + rp);
    }
    double referenceCurrent() const noexcept { return Vplus / R9A; }
};

/**
    The VCO core as a circuit: CV summer, exponential converter, integrator and reset.

    Every quantity is a voltage or current of the schematic. The summer's output is a state
    (C1A), the capacitor voltage of C6A is a state, and the expo pair's output current is solved
    from the transistor equations each sample. Between resets the ramp is exact (constant current
    into C6A over the sample); a reset is placed at its exact time and rendered band-limited.

    Output: the integrator output IC3A in volts (rising ramp, ~0.6 .. 10 V).
*/
class VcoCore
{
public:
    explicit VcoCore (VcoCoreParts p = {}) : parts (p) { update(); }

    void setParts (const VcoCoreParts& p) noexcept
    {
        parts = p;
        update();
    }
    const VcoCoreParts& getParts() const noexcept { return parts; }

    void prepare (double sampleRate) noexcept
    {
        sr = sampleRate;
        update();
        reset();
    }

    void reset (double capVolts = -1.0) noexcept
    {
        vc = capVolts < 0.0 ? parts.rampBottom - iout * parts.R17A : capVolts;
        corr.fill (0.0);
        naive.fill (0.0);
        pos = 0;
        resetThisSample = false;
    }

    /** Settles the CV summer to its DC value for these inputs (use before the first note). */
    void settle (double kcv, double mod = 0.0, double xmod = 0.0, double tune = 0.0) noexcept
    {
        for (int i = 0; i < 64; ++i)
            vout1 = summerTarget (kcv, mod, xmod, tune, solveCurrent (vout1));
        iout = solveCurrent (vout1);
    }

    /**
        Advances one sample.
        @param kcv   key CV from the interface board, volts (1 V/oct)
        @param mod   VCO modulator CV into R98A, volts
        @param xmod  cross-mod / bend CV into R4A, volts
        @param tune  tune CV into R3, volts
        @returns the ramp at the integrator output, volts
    */
    double process (double kcv, double mod = 0.0, double xmod = 0.0, double tune = 0.0) noexcept
    {
        resetThisSample = false;

        // Summer: C1A charges towards the resistive sum with tau = Rf * C1A (exact for a step).
        // The linearity feedback uses last sample's current (it moves far slower than a sample).
        const double target = summerTarget (kcv, mod, xmod, tune, iout);
        vout1 = target + (vout1 - target) * summerDecay;

        // Integrator: constant current into C6A over the sample, reset when the output crosses
        // the comparator threshold.
        iout = solveCurrent (vout1);
        const double slope = iout / parts.C6A; // V/s
        const double th = parts.threshold() - iout * parts.R17A; // capacitor voltage at the threshold
        double t = 0.0; // seconds into this sample
        double v = vc;
        while (slope > 0.0)
        {
            const double toThreshold = (th - v) / slope;
            if (t + toThreshold > period)
                break;
            // Crossing: the output falls to the bottom during the reset pulse, then ramps again.
            const double tCross = t + std::max (0.0, toThreshold);
            const double dead = parts.deadMaxSec * (1.0 - std::exp (-slope * 1e-6 / parts.deadSlopeVPerUs));
            const double tMid = tCross + 0.5 * parts.resetPulseSec; // centroid of the fall
            addStep (parts.rampBottom - parts.threshold(), tMid / period);
            resetThisSample = true;
            resetFrac = 1.0 - std::min (1.0, tCross / period);
            v = parts.rampBottom - iout * parts.R17A; // the output, not the capacitor, restarts there
            t = tCross + dead;
            if (t >= period)
            {
                t = period; // reset pulse runs past the sample end
                break;
            }
        }
        if (slope > 0.0)
            v += slope * (period - t);
        vc = v;
        return emit (vc + iout * parts.R17A);
    }

    /** Output current of the expo converter, amps (last sample). */
    double outputCurrent() const noexcept { return iout; }
    /** Summer output IC1A pin 1, volts. */
    double summerOutput() const noexcept { return vout1; }
    /** True if the ramp reset during the last sample (sync source). */
    bool didReset() const noexcept { return resetThisSample; }
    /** Fraction of the last sample remaining after the reset (0..1). */
    double resetFraction() const noexcept { return resetFrac; }

    /** Samples of latency added by the band-limiting. */
    static constexpr int latency() noexcept { return Tables::kHalf; }

private:
    using Tables = dsp::BlepTables;
    static constexpr int kHalf = Tables::kHalf;
    static constexpr int kLen = 2 * kHalf + 2;

    void update() noexcept
    {
        period = 1.0 / sr;
        summerDecay = std::exp (-period / (parts.feedbackR() * parts.C1A));
        vt = thermalVoltage (parts.temperatureC);
        iref = parts.referenceCurrent();
        rx = parts.transistorRe + parts.transistorRb / parts.transistorBf;
    }

    /** Resistive sum at the summer output for the given expo current (linearity feedback). */
    double summerTarget (double kcv, double mod, double xmod, double tune, double i) const noexcept
    {
        // TR1A carries the tail current (both emitters, base currents included) into the node
        // above R10A + VR3A; R5A from the summing junction (virtual ground) feeds the same node.
        const double rlin = parts.R10A + parts.VR3A;
        const double tail = (iref + i) * (1.0 + 1.0 / parts.transistorBf);
        const double vlin = (tail + parts.Vminus / rlin) / (1.0 / parts.R5A + 1.0 / rlin);
        const double in = kcv / parts.R46A + mod / parts.R98A + xmod / parts.R4A + tune / parts.R3 + vlin / parts.R5A;
        return -parts.feedbackR() * in;
    }

    /**
        Collector current of the output transistor. Reference transistor: base at the divider,
        collector current iref. Output transistor: base grounded. Shared emitter, so
        Vbe_out - Vbe_ref = -Vb, with each Vbe = VT ln(I/Is) + I (Re + Rb/Bf).
    */
    double solveCurrent (double summerOut) noexcept
    {
        // Divider seen by the reference transistor's base, loaded by its base current.
        const double rp = (parts.R13 + parts.R15) * parts.R14 / (parts.R13 + parts.R15 + parts.R14);
        const double rth = parts.R7A * rp / (parts.R7A + rp);
        const double vb = summerOut * parts.divider() - (iref / parts.transistorBf) * rth;
        // Newton from last sample's current: one step reaches ~1e-12 relative error in normal use, a
        // cold start takes more.
        double x = iout > 1e-12 ? iout : iref;
        const int steps = iout > 1e-12 ? 1 : 8;
        for (int i = 0; i < steps; ++i)
        {
            // f(x) = VT ln(x/iref) + (x - iref) rx + vb = 0
            const double f = vt * std::log (x / iref) + (x - iref) * rx + vb;
            const double df = vt / x + rx;
            x = std::max (1e-15, x - f / df);
        }
        return x;
    }

    void addStep (double h, double tFrac) noexcept
    {
        const auto& tab = Tables::get().step;
        const float d = (float) (1.0 - std::clamp (tFrac, 0.0, 1.0));
        for (int k = -kHalf; k <= kHalf; ++k)
            corr[(size_t) ((pos + kHalf + k) % kLen)] += h * Tables::lookup (tab, (float) k + d);
    }

    double emit (double x) noexcept
    {
        naive[(size_t) ((pos + kHalf) % kLen)] = x;
        const double y = naive[(size_t) pos] + corr[(size_t) pos];
        corr[(size_t) pos] = 0.0;
        pos = (pos + 1) % kLen;
        return y;
    }

    VcoCoreParts parts;
    double sr = 96000.0, period = 1.0 / 96000.0, summerDecay = 0.0, vt = 0.0, iref = 0.0, rx = 0.0;
    double vout1 = 0.0, iout = 0.0, vc = 0.6;
    bool resetThisSample = false;
    double resetFrac = 0.0;
    std::array<double, (size_t) kLen> corr {};
    std::array<double, (size_t) kLen> naive {};
    int pos = 0;
};
} // namespace j8::hw
