#pragma once

#include "Common.h"

#include <array>
#include <vector>

namespace artinod
{
/**
    Slow random pitch drift plus a little fast jitter, as in a free-running analogue VCO.
    Output is in cents. Drift is low-pass filtered noise (about 0.3 Hz), jitter is white noise
    low-passed at a few hundred Hz.
*/
class Drift
{
public:
    void prepare (float sr, uint32_t seed) noexcept
    {
        sampleRate = sr;
        rng.seed (seed);
        slowCoef = 1.0f - std::exp (-1.0f / (1.2f * sr)); // ~1.2 s glide between targets
        fastCoef = 1.0f - std::exp (-kTwoPi * 300.0f / sr);
        retargetSamples = (uint32_t) (1.7f * sr);
        counter = (uint32_t) (rng.nextU32() % retargetSamples);
        slow = slowTarget = rng.nextBipolar();
        fast = 0.0f;
    }

    /** @param amount 0..1 scales both components; 1 = up to about +/- 4 cents drift. */
    float process (float amount) noexcept
    {
        if (++counter >= retargetSamples)
        {
            counter = 0;
            slowTarget = rng.nextBipolar();
        }
        slow += (slowTarget - slow) * slowCoef;
        fast += (rng.nextBipolar() - fast) * fastCoef;
        // fast has a standard deviation of about 0.06; normalise it to roughly +/- 1.
        return amount * (kDriftCents * slow + kJitterCents * 16.0f * fast);
    }

    static constexpr float kDriftCents = 4.0f;
    static constexpr float kJitterCents = 0.6f;

private:
    float sampleRate = 48000.0f;
    float slowCoef = 0.0f, fastCoef = 0.0f;
    float slow = 0.0f, slowTarget = 0.0f, fast = 0.0f;
    uint32_t counter = 0, retargetSamples = 48000;
    Random rng;
};

/**
    Fixed component tolerances of one voice card, drawn once from a seed so a given voice
    always sounds the same (like a real unit), scaled by the analogue amount.
*/
struct VoiceTolerance
{
    float vco1Cents = 0.0f;
    float vco2Cents = 0.0f;
    float cutoffOctaves = 0.0f;
    float resonanceScale = 1.0f;
    float envTimeScale = 1.0f;
    float levelScale = 1.0f;
    float pulseWidthOffset = 0.0f;

    static VoiceTolerance make (uint32_t seed, float amount) noexcept
    {
        Random r (seed * 2654435761u + 1u);
        VoiceTolerance t;
        t.vco1Cents = amount * 2.5f * r.nextBipolar();
        t.vco2Cents = amount * 2.5f * r.nextBipolar();
        t.cutoffOctaves = amount * 0.08f * r.nextBipolar(); // about +/- 1 semitone
        t.resonanceScale = 1.0f + amount * 0.04f * r.nextBipolar();
        t.envTimeScale = 1.0f + amount * 0.08f * r.nextBipolar();
        t.levelScale = 1.0f + amount * 0.06f * r.nextBipolar(); // about +/- 0.5 dB
        t.pulseWidthOffset = amount * 0.015f * r.nextBipolar();
        return t;
    }
};

/**
    2:1 decimator: linear-phase half-band FIR (Kaiser-windowed sinc). Used to bring the
    oversampled voice mix back to the host rate.
*/
class HalfbandDecimator
{
public:
    static constexpr int kTaps = 47; // odd, (kTaps - 1) / 2 odd for a true half-band

    HalfbandDecimator()
    {
        const int mid = kTaps / 2;
        const double beta = 7.0;
        auto bessel0 = [] (double x) {
            double sum = 1.0, term = 1.0;
            for (int k = 1; k < 30; ++k)
            {
                term *= (x / (2.0 * k)) * (x / (2.0 * k));
                sum += term;
            }
            return sum;
        };
        double total = 0.0;
        for (int i = 0; i < kTaps; ++i)
        {
            const int n = i - mid;
            const double sinc = n == 0 ? 0.5 : std::sin (0.5 * 3.14159265358979 * n) / (3.14159265358979 * n);
            const double r = (double) n / mid;
            const double w = bessel0 (beta * std::sqrt (std::max (0.0, 1.0 - r * r))) / bessel0 (beta);
            coefs[(size_t) i] = (float) (sinc * w);
            total += coefs[(size_t) i];
        }
        for (auto& c : coefs)
            c = (float) (c / total);
        reset();
    }

    void reset() noexcept
    {
        history.fill (0.0f);
        pos = 0;
    }

    /** Takes two samples at the high rate, returns one at the low rate. */
    float process (float a, float b) noexcept
    {
        push (a);
        push (b);
        float y = 0.0f;
        for (int i = 0; i < kTaps; ++i)
            y += coefs[(size_t) i] * history[(size_t) ((pos + i) % kTaps)];
        return y;
    }

private:
    void push (float x) noexcept
    {
        history[(size_t) pos] = x;
        pos = (pos + 1) % kTaps;
    }

    std::array<float, kTaps> coefs {};
    std::array<float, kTaps> history {};
    int pos = 0;
};
} // namespace artinod
