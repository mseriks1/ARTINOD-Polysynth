#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace artinod
{
inline constexpr float kPi = 3.14159265358979323846f;
inline constexpr float kTwoPi = 2.0f * kPi;

/** Frequency of a MIDI note in Hz, A4 = 440 Hz. */
inline float midiToHz (float note) noexcept
{
    return 440.0f * std::exp2 ((note - 69.0f) / 12.0f);
}

/** Maps a normalised control value 0..1 onto an exponential range lo..hi. */
inline float expMap (float x, float lo, float hi) noexcept
{
    x = std::clamp (x, 0.0f, 1.0f);
    return lo * std::pow (hi / lo, x);
}

/** Pade-style tanh approximation, accurate enough for OTA saturation and much cheaper than std::tanh. */
inline float fastTanh (float x) noexcept
{
    x = std::clamp (x, -3.0f, 3.0f);
    const float x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}

/** Small, fast, deterministic PRNG (xorshift32) used for noise and sample & hold. */
class Random
{
public:
    explicit Random (uint32_t seed = 0x12345678u) noexcept : state (seed ? seed : 1u) {}

    void seed (uint32_t s) noexcept { state = s ? s : 1u; }

    uint32_t nextU32() noexcept
    {
        state ^= state << 13;
        state ^= state >> 17;
        state ^= state << 5;
        return state;
    }

    /** Uniform in [-1, 1). */
    float nextBipolar() noexcept
    {
        return static_cast<float> (nextU32() >> 8) * (2.0f / 16777216.0f) - 1.0f;
    }

private:
    uint32_t state;
};
} // namespace artinod
