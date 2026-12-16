#pragma once

#include "Common.h"

namespace artinod
{
/** Topology-preserving one-pole filter. Base block for the HPF and the ladder stages. */
class OnePole
{
public:
    void reset (float value = 0.0f) noexcept { s = value; }

    /** g = tan(pi * fc / fs). Returns the low-pass output; high-pass = input - low-pass. */
    float processLP (float x, float g) noexcept
    {
        const float G = g / (1.0f + g);
        const float v = (x - s) * G;
        const float y = v + s;
        s = y + v;
        return y;
    }

    float processHP (float x, float g) noexcept { return x - processLP (x, g); }

    float state() const noexcept { return s; }

private:
    float s = 0.0f;
};

/**
    The source-mixer high-pass filter: one pole, 6 dB/octave, no resonance.

    The cutoff range of the hardware slider is not given in the manuals we have. Until it is
    measured, the range below is a working assumption (see docs/open-questions.md).
*/
class HighPass6
{
public:
    void prepare (float sr) noexcept { sampleRate = sr; }
    void reset() noexcept { lp.reset(); }

    /** amount 0..1, 0 leaves the signal untouched. */
    float process (float x, float amount) noexcept
    {
        if (amount <= 0.0f)
        {
            lp.processLP (x, 0.0f);
            return x;
        }
        const float fc = expMap (amount, kMinHz, kMaxHz);
        const float g = std::tan (kPi * std::min (fc, 0.45f * sampleRate) / sampleRate);
        return lp.processHP (x, g);
    }

    static constexpr float kMinHz = 15.0f;
    static constexpr float kMaxHz = 2000.0f;

    /**
        Corner for the circuit HPF. The OTA-C stage always has some bias current, so even at 0 it
        blocks DC (the waveform converters output 0..10 V). 10 Hz at 0 is an assumption.
    */
    static float cutoffFor (float amount) noexcept
    {
        return amount <= 0.0f ? 10.0f : expMap (amount, kMinHz, kMaxHz);
    }

private:
    float sampleRate = 48000.0f;
    OnePole lp;
};

/**
    Four-stage OTA low-pass cascade modelled after the IR3109 filter core.

    Structure from the module board schematic: four identical OTA integrator stages with equal
    capacitors, resonance fed back from the fourth stage to the input through an op-amp, and a
    pair of JFET switches that take the output after stage 2 (12 dB/oct) or stage 4 (24 dB/oct).

    Solved as a zero-delay-feedback cascade: the linear feedback loop is solved exactly each
    sample, and each stage input passes through an OTA tanh. With the tanh in place the solution
    is approximate, but it stays stable at full resonance and self-oscillates in tune.
*/
class OtaLadder
{
public:
    enum class Slope
    {
        dB12,
        dB24
    };

    void prepare (float sr) noexcept { sampleRate = sr; }

    void reset() noexcept
    {
        for (auto& st : stages)
            st.reset();
    }

    void setSlope (Slope s) noexcept { slope = s; }

    /**
        @param x          input
        @param cutoffHz   cutoff frequency
        @param resonance  0..1; 1 is just past self-oscillation
    */
    float process (float x, float cutoffHz, float resonance) noexcept
    {
        const float fc = std::clamp (cutoffHz, 5.0f, 0.45f * sampleRate);
        const float g = std::tan (kPi * fc / sampleRate);
        const float G = g / (1.0f + g);

        // k = 4 is the linear self-oscillation threshold of a four-pole ladder.
        const float k = 4.2f * std::clamp (resonance, 0.0f, 1.0f);

        // Each stage: y = G*x + (1-G)*... written as y = G*x + S_i/(1+g), with S_i = state/(1+g).
        float S[4];
        for (int i = 0; i < 4; ++i)
            S[i] = stages[i].state() / (1.0f + g);

        const float G2 = G * G;
        const float G3 = G2 * G;
        const float G4 = G3 * G;
        const float sigma = G3 * S[0] + G2 * S[1] + G * S[2] + S[3];

        // Linear estimate of the fourth stage output, then the feedback.
        const float y4Estimate = (G4 * x + sigma) / (1.0f + k * G4);
        const float u = fastTanh (x - k * y4Estimate);

        float y = u;
        float tap2 = 0.0f;
        for (int i = 0; i < 4; ++i)
        {
            y = stages[i].processLP (i == 0 ? y : fastTanh (y), g);
            if (i == 1)
                tap2 = y;
        }

        // A four-pole ladder loses passband gain as resonance rises; the hardware does too.
        return slope == Slope::dB24 ? y : tap2;
    }

private:
    float sampleRate = 48000.0f;
    Slope slope = Slope::dB24;
    OnePole stages[4];
};
} // namespace artinod
