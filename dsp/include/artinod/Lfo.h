#pragma once

#include "Common.h"

namespace artinod
{
/**
    The LFO lives on the module controller, one per panel layer (upper/lower), not per voice.
    Waves: sine, falling ramp, square, and random sample & hold. The delay fades the output in
    after a key is pressed when no other key is held.
*/
class Lfo
{
public:
    enum class Wave
    {
        Sine,
        RampDown,
        Square,
        Random
    };

    /** Rate range from the specification sheet (OCR of the scan; to be verified). */
    static constexpr float kMinHz = 0.05f;
    static constexpr float kMaxHz = 40.0f;
    /** Maximum delay, from service adjustment 21 (about 4 s). */
    static constexpr float kMaxDelaySec = 4.0f;

    void prepare (float sr) noexcept { sampleRate = sr; }

    void reset() noexcept
    {
        phase = 0.0f;
        held = 0.0f;
        delayGain = 1.0f;
    }

    void setWave (Wave w) noexcept { wave = w; }
    void setRate (float hz) noexcept { rateHz = std::clamp (hz, kMinHz, kMaxHz); }
    void setDelay (float seconds) noexcept { delaySec = std::clamp (seconds, 0.0f, kMaxDelaySec); }

    /** Call on the first key-down after all keys were released. */
    void retriggerDelay() noexcept { delayGain = delaySec > 0.0f ? 0.0f : 1.0f; }

    /** Returns a bipolar value in -1..1. */
    float process() noexcept
    {
        phase += rateHz / sampleRate;
        if (phase >= 1.0f)
        {
            phase -= 1.0f;
            held = rng.nextBipolar();
        }

        if (delayGain < 1.0f)
            delayGain = std::min (1.0f, delayGain + 1.0f / (std::max (delaySec, 1.0e-3f) * sampleRate));

        float out = 0.0f;
        switch (wave)
        {
            case Wave::Sine:
                out = std::sin (kTwoPi * phase);
                break;
            case Wave::RampDown:
                out = 1.0f - 2.0f * phase;
                break;
            case Wave::Square:
                out = phase < 0.5f ? 1.0f : -1.0f;
                break;
            case Wave::Random:
                out = held;
                break;
        }
        return out * delayGain;
    }

private:
    float sampleRate = 48000.0f;
    float phase = 0.0f;
    float rateHz = 5.0f;
    float delaySec = 0.0f;
    float delayGain = 1.0f;
    float held = 0.0f;
    Wave wave = Wave::Sine;
    Random rng { 0xC0FFEEu };
};
} // namespace artinod
