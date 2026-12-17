#pragma once

#include "Circuit.h"

#include <array>
#include <cmath>

namespace artinod
{
namespace detail
{
/**
    Band-limited step (BLEP) and ramp (BLAMP) residual tables.

    The residual is the difference between a band-limited edge (the integral of a windowed sinc)
    and the ideal edge. Adding it around each discontinuity removes the aliasing that an ideal
    edge would produce, while leaving the waveform's shape and level untouched. The kernel is
    linear phase, so edges stay symmetric like the hardware's (a falling saw stays a mirror of a
    rising one), at the cost of kHalf samples of latency.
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
} // namespace detail

/**
    Model of the module board's VCO: an exponential converter charges C (the timing capacitor)
    into a rising ramp, a TL080 comparator resets it through a JFET at the top, and the waveform
    converters derive triangle, pulse and (VCO-2) sine from that ramp.

    One phase accumulator stands in for the capacitor voltage. Every discontinuity (ramp reset,
    pulse edges, hard sync) gets a BLEP and every corner (triangle tips) a BLAMP, placed at its
    exact sub-sample time, so the waveforms are those of the hardware up to 0.9 x Nyquist and
    alias-free beyond. Output is delayed by BlepTables::kHalf samples.
*/
class Vco
{
public:
    enum class Wave
    {
        Triangle,
        Saw,
        Pulse,  // variable width, set with setPulseWidth()
        Square, // fixed 50 %
        Sine,   // shaped triangle, as the waveform converter does it
        Noise
    };

    /** Narrowest pulse the hardware makes: 30 us space at C2 (130.8 Hz), service adjustment 11. */
    static constexpr float kMinSpace = 30.0e-6f * 130.81f;

    /** Ramp reset time (JFET discharge), about 1 us on the hardware. */
    static constexpr float kResetSec = 1.0e-6f;

    void prepare (float newSampleRate) noexcept { sampleRate = newSampleRate; }
    void reset (float startPhase = 0.0f) noexcept
    {
        phase = startPhase;
        wrappedThisSample = false;
        corr.fill (0.0f);
        naive.fill (0.0f);
        pos = 0;
    }

    void setWave (Wave w) noexcept { wave = w; }

    /** Fraction of the period the pulse is high; 0.5 = square. The hardware narrows the low part. */
    void setPulseWidth (float pw) noexcept { pulseWidth = std::clamp (pw, kMinSpace, 1.0f - kMinSpace); }

    /** True when the phase wrapped during the last call to process(); used as sync source. */
    bool wrapped() const noexcept { return wrappedThisSample; }

    /** Fraction of the sample (0..1) after which the wrap happened, valid when wrapped(). */
    float wrapFraction() const noexcept { return wrapFrac; }

    /**
        Renders one sample.
        @param freqHz     instantaneous frequency (after expo conversion, FM included)
        @param syncWrap   true if the master oscillator wrapped this sample (hard sync)
        @param syncFrac   fraction of the sample at which the master wrapped
    */
    float process (float freqHz, bool syncWrap = false, float syncFrac = 0.0f) noexcept
    {
        const float dt = std::clamp (freqHz / sampleRate, 0.0f, 0.45f);
        wrappedThisSample = false;

        if (wave == Wave::Noise)
        {
            phase += dt;
            phase -= std::floor (phase);
            return emit (noise.nextBipolar());
        }

        const float pw = wave == Wave::Square ? 0.5f : pulseWidth;
        // Sync splits the sample in two: free-running up to the master's wrap, then restart at 0.
        const float tSync = syncWrap ? std::clamp (syncFrac, 0.0f, 1.0f) : 1.0f;
        runSegment (phase, dt, 0.0f, tSync, pw);
        if (syncWrap)
        {
            const float before = phase + dt * tSync;
            const float from = before - std::floor (before);
            addEdges (from, 0.0f, dt, tSync, pw);
            phase = 0.0f;
            runSegment (0.0f, dt, tSync, 1.0f, pw);
            phase = dt * (1.0f - tSync);
            wrappedThisSample = true;
            wrapFrac = 1.0f - tSync;
        }
        else
        {
            phase += dt;
            if (phase >= 1.0f)
                phase -= 1.0f;
        }
        return emit (shape (phase, pw));
    }

private:
    using Tables = detail::BlepTables;
    static constexpr int kHalf = Tables::kHalf;
    static constexpr int kLen = 2 * kHalf + 2;

    /** Ideal waveform at a phase, before band-limiting. */
    float shape (float ph, float pw) const noexcept
    {
        switch (wave)
        {
            case Wave::Saw: return 2.0f * ph - 1.0f;
            case Wave::Pulse:
            case Wave::Square: return ph < pw ? 1.0f : -1.0f;
            case Wave::Triangle: return triangle (ph);
            case Wave::Sine: return circuit::diffPairSine (triangle (ph));
            case Wave::Noise: break;
        }
        return 0.0f;
    }

    /**
        The triangle converter folds the ramp around its midpoint. Its peak falls where the ramp
        resets, so the reset's notch sits at the top, as on the hardware's scope traces.
    */
    static float triangle (float ph) noexcept { return 4.0f * std::abs (ph - 0.5f) - 1.0f; }

    /** Slope of the shape in output units per unit phase (for BLAMPs at corners). */
    float slopeAt (float ph) const noexcept
    {
        const float s = ph < 0.5f ? -4.0f : 4.0f;
        if (wave == Wave::Triangle)
            return s;
        if (wave == Wave::Sine)
        {
            const float tri = triangle (ph);
            constexpr float d = 1.0e-3f;
            return s * (circuit::diffPairSine (tri + d) - circuit::diffPairSine (tri - d)) / (2.0f * d);
        }
        if (wave == Wave::Saw)
            return 2.0f;
        return 0.0f;
    }

    /**
        Finds the events of a free-running stretch of the ramp within this sample, from sample
        time t0 to t1 (0..1, 1 = the current output sample), starting at phase ph0.
    */
    void runSegment (float ph0, float dt, float t0, float t1, float pw) noexcept
    {
        if (dt <= 0.0f || t1 <= t0)
            return;
        const float span = dt * (t1 - t0);
        const float end = ph0 + span; // unwrapped; the same sum the phase update makes
        auto eventAt = [&] (float target) -> float // sample time at which the phase hits target
        {
            if (ph0 < target && end >= target)
                return t0 + (target - ph0) / dt;
            if (end >= target + 1.0f)
                return t0 + (target + 1.0f - ph0) / dt;
            return -1.0f;
        };

        // Ramp reset at phase 1 (0).
        const float tw = eventAt (1.0f);
        if (tw >= 0.0f)
        {
            wrappedThisSample = true;
            wrapFrac = 1.0f - tw;
            switch (wave)
            {
                case Wave::Saw: addStep (-2.0f, tw); break;
                case Wave::Pulse:
                case Wave::Square: addStep (2.0f, tw); break;
                case Wave::Triangle:
                case Wave::Sine:
                    addRamp (slopeAt (0.0f) - slopeAt (0.999999f), dt, tw);
                    addResetNotch (tw);
                    break;
                case Wave::Noise: break;
            }
        }
        if (wave == Wave::Pulse || wave == Wave::Square)
        {
            const float te = eventAt (pw);
            if (te >= 0.0f)
                addStep (-2.0f, te);
        }
        else if (wave == Wave::Triangle || wave == Wave::Sine)
        {
            const float tm = eventAt (0.5f);
            if (tm >= 0.0f)
                addRamp (slopeAt (0.5f) - slopeAt (0.499999f), dt, tm);
        }
    }

    /** Edges caused by a sync jump from phase `from` to `to` at sample time t. */
    void addEdges (float from, float to, float dt, float t, float pw) noexcept
    {
        const float jump = shape (to, pw) - shape (from, pw);
        if (jump != 0.0f)
            addStep (jump, t);
        const float kink = slopeAt (to) - slopeAt (from);
        if (kink != 0.0f && wave != Wave::Saw)
            addRamp (kink, dt, t);
    }

    /** Adds a step of height h at sample time t (0..1 within the current sample). */
    void addStep (float h, float t) noexcept
    {
        const auto& tab = Tables::get().step;
        const float d = 1.0f - t; // how far before the current sample the edge happened
        for (int k = -kHalf; k <= kHalf; ++k)
            corr[(size_t) ((pos + kHalf + k) % kLen)] += h * Tables::lookup (tab, (float) k + d);
    }

    /** Adds a slope change of `dSlope` (per unit phase) at sample time t. */
    void addRamp (float dSlope, float dt, float t) noexcept
    {
        const auto& tab = Tables::get().ramp;
        const float d = 1.0f - t;
        const float h = dSlope * dt; // slope change per sample
        for (int k = -kHalf; k <= kHalf; ++k)
            corr[(size_t) ((pos + kHalf + k) % kLen)] += h * Tables::lookup (tab, (float) k + d);
    }

    /**
        While the JFET (TR2A) discharges the timing capacitor, the ramp sweeps its whole range in
        about kResetSec and the triangle converter follows it down and back up: a narrow V-shaped
        notch from the top of the triangle (and of the sine made from it). Far shorter than a
        sample, so it is added as a band-limited impulse with the notch's area.
    */
    void addResetNotch (float t) noexcept
    {
        const float depth = wave == Wave::Sine ? circuit::diffPairSine (1.0f) - circuit::diffPairSine (-1.0f) : 2.0f;
        const float area = -0.5f * depth * kResetSec * sampleRate; // V notch: half of depth x width
        const auto& tab = Tables::get().impulse;
        const float d = 1.0f - t;
        for (int k = -kHalf; k <= kHalf; ++k)
            corr[(size_t) ((pos + kHalf + k) % kLen)] += area * Tables::lookup (tab, (float) k + d);
    }

    /** Pushes the ideal sample into the delay line and returns the corrected, delayed sample. */
    float emit (float x) noexcept
    {
        naive[(size_t) ((pos + kHalf) % kLen)] = x;
        const float y = naive[(size_t) pos] + corr[(size_t) pos];
        corr[(size_t) pos] = 0.0f;
        pos = (pos + 1) % kLen;
        return y;
    }

    float sampleRate = 48000.0f;
    float phase = 0.0f;
    float pulseWidth = 0.5f;
    float wrapFrac = 0.0f;
    bool wrappedThisSample = false;
    Wave wave = Wave::Saw;
    std::array<float, (size_t) kLen> corr {};
    std::array<float, (size_t) kLen> naive {};
    int pos = 0;
    Random noise { 0xBADC0DEu };
};
} // namespace artinod
