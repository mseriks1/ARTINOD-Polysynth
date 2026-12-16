#pragma once

#include "Circuit.h"

namespace artinod
{
/**
    Band-limited model of the sawtooth-core VCO.

    The hardware VCO is an exponential converter driving an integrator that is reset
    at the top of each ramp; triangle, pulse and sine are derived from that ramp by
    waveshapers. We keep the same structure: one phase accumulator, with PolyBLEP
    correction on every discontinuity (ramp reset, pulse edges, hard sync).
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

    void prepare (float newSampleRate) noexcept { sampleRate = newSampleRate; }
    void reset (float startPhase = 0.0f) noexcept
    {
        phase = startPhase;
        wrappedThisSample = false;
    }

    void setWave (Wave w) noexcept { wave = w; }

    /** Pulse width 0.5 = square. Hardware narrows from square towards a thin pulse. */
    void setPulseWidth (float pw) noexcept { pulseWidth = std::clamp (pw, 0.02f, 0.98f); }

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
            advance (dt);
            return noise.nextBipolar();
        }

        const float prevPhase = phase;
        advance (dt);

        float syncJumpFrom = 0.0f;
        if (syncWrap)
        {
            // Phase restarts at the master's wrap point; remember where we were for the BLEP.
            syncJumpFrom = prevPhase + dt * (1.0f - syncFrac);
            syncJumpFrom -= std::floor (syncJumpFrom);
            phase = dt * syncFrac;
            wrappedThisSample = true;
            wrapFrac = 1.0f - syncFrac;
        }

        float out = 0.0f;
        switch (wave)
        {
            case Wave::Saw:
            {
                out = 2.0f * phase - 1.0f;
                // A normal reset jumps by 2 (from +1 to -1); a sync reset jumps from wherever the ramp was.
                const float jump = syncWrap ? syncJumpFrom : 1.0f;
                out -= jump * polyBlep (phase, dt);
                break;
            }
            case Wave::Pulse:
            case Wave::Square:
            {
                const float pw = (wave == Wave::Square) ? 0.5f : pulseWidth;
                out = phase < pw ? 1.0f : -1.0f;
                out += polyBlep (phase, dt);
                float shifted = phase - pw;
                if (shifted < 0.0f)
                    shifted += 1.0f;
                out -= polyBlep (shifted, dt);
                break;
            }
            case Wave::Triangle:
            case Wave::Sine:
            {
                // Triangle harmonics fall at 12 dB/octave, so the naive shape aliases far less than
                // saw or pulse. The sine converter rounds it further.
                out = 1.0f - 4.0f * std::abs (phase - 0.5f);
                if (wave == Wave::Sine)
                    out = sineShaper (out);
                break;
            }
            case Wave::Noise:
                break;
        }
        return out;
    }

private:
    void advance (float dt) noexcept
    {
        phase += dt;
        if (phase >= 1.0f)
        {
            phase -= 1.0f;
            wrappedThisSample = true;
            wrapFrac = dt > 0.0f ? phase / dt : 0.0f;
        }
    }

    /** Two-sample polynomial BLEP residual. t = phase (0..1), dt = phase increment. */
    static float polyBlep (float t, float dt) noexcept
    {
        if (dt <= 0.0f)
            return 0.0f;
        if (t < dt)
        {
            t /= dt;
            return t + t - t * t - 1.0f;
        }
        if (t > 1.0f - dt)
        {
            t = (t - 1.0f) / dt;
            return t * t + t + t + 1.0f;
        }
        return 0.0f;
    }

    /** Triangle-to-sine converter: the TR10A/TR11A differential pair (module board, VCO-2). */
    static float sineShaper (float tri) noexcept { return circuit::diffPairSine (std::clamp (tri, -1.0f, 1.0f)); }

    float sampleRate = 48000.0f;
    float phase = 0.0f;
    float pulseWidth = 0.5f;
    float wrapFrac = 0.0f;
    bool wrappedThisSample = false;
    Wave wave = Wave::Saw;
    Random noise { 0xBADC0DEu };
};
} // namespace artinod
