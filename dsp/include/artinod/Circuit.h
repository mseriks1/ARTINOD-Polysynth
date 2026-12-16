#pragma once

#include "Common.h"

/**
    Circuit-level models of the voice board stages, in volts, with the component values of
    the service manual (module board, p. 12). See docs/circuits/voice-board.md for the
    derivation and spice/ for the reference simulations these models are tested against.

    Every OTA (BA662 and the cells inside the IR3109) is a bipolar differential pair:
        Iout = Iabc * tanh (Vd / (2 Vt)).
*/
namespace artinod::circuit
{
/** 2 * thermal voltage at about 27 C. */
inline constexpr float k2Vt = 2.0f * 0.02585f;

/** tanh(u)/u, the large-signal gain of a differential pair relative to its small-signal gain. */
inline float tanhRatio (float u) noexcept
{
    if (std::abs (u) < 1.0e-4f)
        return 1.0f;
    return std::tanh (u) / u;
}

/** First-order DC-blocking high-pass (coupling capacitor into a resistor). */
struct Coupling
{
    void prepare (float sr, float cornerHz) noexcept { g = std::tan (kPi * cornerHz / sr); g = g / (1.0f + g); }
    void reset() noexcept { s = 0.0f; }
    float process (float x) noexcept
    {
        const float v = (x - s) * g;
        const float lp = v + s;
        s = lp + v;
        return x - lp;
    }
    float g = 0.0f, s = 0.0f;
};

/**
    Source mixer (IC8A, IC15A BA662 into IC24 TL082, section 6).
    Each VCO waveform (0..10 V or +/-5 V) reaches its OTA through 100k into 470 ohm on both
    inputs. The OTA currents are summed in a 100k transimpedance stage. The bias for full
    level is set so that a 0..10 V square gives 10 Vpp at TP4A (service note).
*/
struct SourceMixer
{
    /** Volts at the OTA input per volt of VCO output, over 2Vt: 470 / 100470 / 0.0517. */
    static constexpr float kInScale = (470.0f / 100470.0f) / k2Vt;
    /** I_abc * 100k for 10 Vpp out with a 0..10 V square at full level. */
    static inline const float kFullScale = 10.0f / std::tanh (10.0f * kInScale);

    /** levels 0..1 are the OTA bias currents relative to full. Output is inverted like IC24. */
    static float process (float vco1Volts, float level1, float vco2Volts, float level2) noexcept
    {
        return -kFullScale * (level1 * std::tanh (vco1Volts * kInScale) + level2 * std::tanh (vco2Volts * kInScale));
    }
};

/**
    HPF (IC26A BA662 with C45A 680 pF, TR19A follower, section 7).
    The input drives the bottom of C45A; the OTA, fed back through 150k into 470 ohm, drives
    the top. That is a first-order high-pass: out = in - lowpass(in), with the OTA's tanh
    acting on 0.31 % of the output voltage.
*/
class OtaHighPass
{
public:
    static constexpr float kFbScale = (470.0f / 150470.0f) / k2Vt;

    void prepare (float sr) noexcept { sampleRate = sr; }
    void reset() noexcept { s = 0.0f; lastOut = 0.0f; }

    /** Sets the capacitor charge for a steady input of dc volts (no output step). */
    void preset (float dc) noexcept { s = dc; lastOut = 0.0f; }

    float process (float x, float cutoffHz) noexcept
    {
        const float sat = tanhRatio (lastOut * kFbScale);
        float g = std::tan (kPi * std::min (cutoffHz * sat, 0.45f * sampleRate) / sampleRate);
        g = g / (1.0f + g);
        const float v = (x - s) * g;
        const float lp = v + s;
        s = lp + v;
        lastOut = x - lp;
        return lastOut;
    }

private:
    float sampleRate = 48000.0f;
    float s = 0.0f, lastOut = 0.0f;
};

/**
    VCF: IR3109 with four inverting OTA low-pass stages and BA662 resonance (section 8).

    Stage n: OTA input node = 560 ohm to ground, fed by 68k from the previous stage (150k for
    stage 1, from the HPF) and 68k from its own output. The OTA integrates into 240 pF and
    the internal buffer drives the next 68k. DC gain: stage 1 -68/150, stages 2-4 -1.

    Resonance: pin 15 -> 100k + 0.47 uF -> 1.5k (1/67.7) into one input of IC25A; the other
    input gets the filter input through 0.1 uF, 150k/10k and 100k/1.5k (bass compensation).
    IC25A's current is fed back into the stage-1 node.

    Solved per sample as a zero-delay-feedback system. The tanh of each OTA enters as its
    large-signal gain ratio, refined with one corrector pass.
*/
class Ir3109
{
public:
    enum class Output
    {
        Pole2, // pin 7, 12 dB
        Pole4  // pin 15, 24 dB
    };

    /** Input-stage gain 68k/150k. */
    static constexpr float kInGain = 68.0f / 150.0f;
    /** OTA input volts over 2Vt per volt of (stage in + stage out): 68k||68k||560 / 68k / 2Vt. */
    static constexpr float kNodeScale = (1.0f / (2.0f / 68000.0f + 1.0f / 560.0f)) / 68000.0f / k2Vt;
    /** Resonance OTA input divider 1.5k/101.5k, over 2Vt. */
    static constexpr float kResScale = (1500.0f / 101500.0f) / k2Vt;
    /** Bass-compensation copy of the input, in pin-15 volts: 10k/160k (R137A/R138A), same 100k/1.5k after. */
    static constexpr float kCompGain = 10.0f / 160.0f;

    void prepare (float sr) noexcept
    {
        sampleRate = sr;
        resCoupling.prepare (sr, 1.0f / (kTwoPi * 101500.0f * 0.47e-6f));
        compCoupling.prepare (sr, 1.0f / (kTwoPi * 160000.0f * 0.1e-6f));
        reset();
    }

    void reset() noexcept
    {
        for (auto& v : s)
            v = 0.0f;
        for (auto& v : y)
            v = 0.0f;
        resCoupling.reset();
        compCoupling.reset();
        lastFb = 0.0f;
    }

    /**
        @param x         input in volts (HPF output)
        @param cutoffHz  small-signal cutoff of each stage
        @param k         resonance loop gain at small signal (4 = edge of self-oscillation)
        @return          selected output in volts
    */
    float process (float x, float cutoffHz, float k, Output out) noexcept
    {
        const float wc = std::min (cutoffHz, 0.45f * sampleRate);
        const float g = std::tan (kPi * wc / sampleRate);

        // DC blocking in the resonance and compensation paths, run on last sample's output.
        const float comp = kCompGain * compCoupling.process (x);
        const float y4ac = resCoupling.process (y[3]) - y[3]; // high-passed minus raw = -lowpart

        // Large-signal gain ratios, first from the previous sample's node voltages.
        float sat[4], satR;
        auto updateSat = [&] (float in1) {
            sat[0] = tanhRatio ((y[0] - in1) * kNodeScale);
            sat[1] = tanhRatio ((y[1] + y[0]) * kNodeScale);
            sat[2] = tanhRatio ((y[2] + y[1]) * kNodeScale);
            sat[3] = tanhRatio ((y[3] + y[2]) * kNodeScale);
            satR = tanhRatio ((y[3] - comp) * kResScale);
        };
        updateSat (-kInGain * x + lastFb);

        float yn[4];
        for (int pass = 0; pass < 2; ++pass)
        {
            float G[4], S[4];
            for (int i = 0; i < 4; ++i)
            {
                const float gi = g * sat[i];
                G[i] = gi / (1.0f + gi);
                S[i] = s[i] / (1.0f + gi);
            }
            // y4 = A*y1 + B through the three inverting stages.
            const float A = -G[1] * G[2] * G[3];
            const float B = G[3] * G[2] * S[1] - G[3] * S[2] + S[3];
            const float kr = k * satR;
            // Stage 1 input (non-inverted form): -(gain*x) + kr*(y4 - comp), see doc 8.2/8.3.
            const float drive = -kInGain * x - kr * comp + kr * (B + y4ac);
            yn[0] = (G[0] * drive + S[0]) / (1.0f - G[0] * kr * A);
            yn[1] = -G[1] * yn[0] + S[1];
            yn[2] = -G[2] * yn[1] + S[2];
            yn[3] = -G[3] * yn[2] + S[3];

            if (pass == 0)
            {
                const float in1 = -kInGain * x + kr * (yn[3] + y4ac - comp);
                sat[0] = tanhRatio ((yn[0] - in1) * kNodeScale);
                sat[1] = tanhRatio ((yn[1] + yn[0]) * kNodeScale);
                sat[2] = tanhRatio ((yn[2] + yn[1]) * kNodeScale);
                sat[3] = tanhRatio ((yn[3] + yn[2]) * kNodeScale);
                satR = tanhRatio ((yn[3] - comp) * kResScale);
            }
            else
            {
                lastFb = kr * (yn[3] + y4ac - comp);
            }
        }

        // Commit the TPT states with the final stage inputs.
        float in = -kInGain * x + lastFb;
        for (int i = 0; i < 4; ++i)
        {
            const float gi = g * sat[i];
            const float v = (in - s[i]) * gi / (1.0f + gi);
            s[i] = yn[i] + v;
            y[i] = yn[i];
            in = -yn[i];
        }
        return out == Output::Pole2 ? y[1] : y[3];
    }

    float getStage (int i) const noexcept { return y[i]; }

private:
    float sampleRate = 48000.0f;
    float s[4] {}, y[4] {};
    float lastFb = 0.0f;
    Coupling resCoupling, compCoupling;
};

/**
    VCA (IC28A BA662 into IC29, section 10). Filter output through 1 uF and 100k/470 into the
    OTA; linear current control from the envelope (0..10 V at TP7A). Calibrated so that the
    full-level square through an open filter gives 3 Vpp at OUT A.
*/
struct OtaVca
{
    static constexpr float kInScale = (470.0f / 100470.0f) / k2Vt;
    /** 3 Vpp out for 4.53 Vpp in (10 Vpp square x 0.453) at full control. */
    static inline const float kFullScale = 1.5f / std::tanh (0.5f * 10.0f * Ir3109::kInGain * kInScale);

    /** control 0..1 (TP7A / 10 V). */
    static float process (float x, float control) noexcept
    {
        return kFullScale * control * std::tanh (x * kInScale);
    }
};

/** Transistor differential-pair sine shaper (TR10A/TR11A): triangle +/-1 to sine, +/-1. */
inline float diffPairSine (float tri) noexcept
{
    // Drive that minimises the third harmonic of a tanh shaper, as trimmed on the board.
    constexpr float kDrive = 1.6f;
    static const float norm = 1.0f / std::tanh (kDrive);
    return std::tanh (kDrive * tri) * norm;
}
} // namespace artinod::circuit
