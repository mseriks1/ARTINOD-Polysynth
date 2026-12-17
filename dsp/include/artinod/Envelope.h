#pragma once

#include "Common.h"

namespace artinod
{
/**
    ADSR modelled after the IR3R01 envelope chip: RC-style exponential segments.

    The attack charges towards a target above the peak and is cut off when it reaches the peak,
    which gives the slightly convex analogue attack. Decay and release are exponential falls.
    Times are specified as the time to (nearly) complete the segment, 1 ms to 5 s as in the spec.
*/
class Envelope
{
public:
    enum class Stage
    {
        Idle,
        Attack,
        Decay,
        Sustain,
        Release
    };

    struct Params
    {
        float attackSec = 0.005f;
        float decaySec = 0.3f;
        float sustain = 0.7f;
        float releaseSec = 0.3f;
        /** 0..1: how much higher notes shorten A, D and R (key follow switch). */
        float keyFollow = 0.0f;
    };

    static constexpr float kMinTime = 0.001f;
    static constexpr float kMaxTime = 5.0f;

    /** Maps a 0..1 slider to seconds over the 1 ms .. 5 s range (decay, release: assumed). */
    static float sliderToSeconds (float x) noexcept { return expMap (x, kMinTime, kMaxTime); }

    /**
        Attack slider at 10 is trimmed to a 6 s attack period (service notes, adjustment 20,
        "Envelope total time", VR22/VR23). The owner's manual spec says 1 ms - 5 s.
    */
    static constexpr float kMaxAttack = 6.0f;
    static float attackSliderToSeconds (float x) noexcept { return expMap (x, kMinTime, kMaxAttack); }

    /** Attack target relative to peak. A working value until measured on hardware. */
    static constexpr float kAttackOvershoot = 1.3f;

    void prepare (float sr) noexcept { sampleRate = sr; }

    void reset() noexcept
    {
        stage = Stage::Idle;
        value = 0.0f;
    }

    void setParams (const Params& p) noexcept { params = p; }

    /** @param note MIDI note number, used for key follow (pivot at middle C). */
    void gateOn (float note) noexcept
    {
        keyScale = std::exp2 (-params.keyFollow * (note - 60.0f) / 24.0f);
        stage = Stage::Attack;
    }

    void gateOff() noexcept
    {
        if (stage != Stage::Idle)
            stage = Stage::Release;
    }

    /** Instant release, used by Poly-2 for notes that lose their voice. */
    void kill() noexcept
    {
        stage = Stage::Idle;
        value = 0.0f;
    }

    bool isActive() const noexcept { return stage != Stage::Idle; }
    Stage getStage() const noexcept { return stage; }
    float getValue() const noexcept { return value; }

    float process() noexcept
    {
        switch (stage)
        {
            case Stage::Idle:
                return 0.0f;

            case Stage::Attack:
            {
                // Time constant chosen so the RC curve reaches 1.0 at attackSec.
                const float t = std::max (params.attackSec * keyScale, kMinTime);
                const float tau = t / std::log (kAttackOvershoot / (kAttackOvershoot - 1.0f));
                value += (kAttackOvershoot - value) * coef (tau);
                if (value >= 1.0f)
                {
                    value = 1.0f;
                    stage = Stage::Decay;
                }
                break;
            }

            case Stage::Decay:
            {
                const float tau = std::max (params.decaySec * keyScale, kMinTime) / kTimeToTau;
                value += (params.sustain - value) * coef (tau);
                if (std::abs (value - params.sustain) < 1.0e-4f)
                {
                    value = params.sustain;
                    stage = Stage::Sustain;
                }
                break;
            }

            case Stage::Sustain:
                // Follow sustain-slider moves smoothly while held.
                value += (params.sustain - value) * coef (0.005f);
                break;

            case Stage::Release:
            {
                const float tau = std::max (params.releaseSec * keyScale, kMinTime) / kTimeToTau;
                value -= value * coef (tau);
                if (value < 1.0e-5f)
                {
                    value = 0.0f;
                    stage = Stage::Idle;
                }
                break;
            }
        }
        return value;
    }

private:
    /** A segment is considered finished after ~ 4.6 time constants (1 % left). */
    static constexpr float kTimeToTau = 4.6f;

    float coef (float tau) const noexcept { return 1.0f - std::exp (-1.0f / (tau * sampleRate)); }

    float sampleRate = 48000.0f;
    float value = 0.0f;
    float keyScale = 1.0f;
    Stage stage = Stage::Idle;
    Params params;
};
} // namespace artinod
