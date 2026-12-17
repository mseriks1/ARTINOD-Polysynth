#pragma once

#include "Analog.h"
#include "Circuit.h"
#include "Envelope.h"
#include "Filters.h"
#include "Vco.h"

namespace artinod
{
/** Every programmable control of one synth layer, in normalised or physical units. */
struct VoiceParams
{
    // VCO-1
    int vco1Range = 1; // 0 = 16', 1 = 8', 2 = 4', 3 = 2'
    Vco::Wave vco1Wave = Vco::Wave::Saw; // Triangle, Saw, Pulse, Square
    float crossMod = 0.0f; // 0..1, VCO-2 -> VCO-1 exponential FM

    // VCO-2
    float vco2Semis = 0.0f; // -12..+24 semitone steps around 8'
    float vco2Fine = 0.06f; // -0.5..+0.5 semitone
    bool vco2LowFreq = false; // LOW range: sub-audio, ignores keyboard
    bool vco2Sync = false;
    Vco::Wave vco2Wave = Vco::Wave::Saw; // Sine, Saw, Pulse, Noise

    // VCO modulator
    float vcoLfoMod = 0.0f; // 0..1, full = +/- 1 octave (service adjustment 22)
    float vcoEnvMod = 0.0f; // 0..1, full ENV-1 = +3 octaves (service adjustment 8)
    int vcoModDest = 1; // 0 = VCO-1, 1 = both, 2 = VCO-2
    float pwAmount = 0.0f; // 0..1
    int pwmSource = 1; // 0 = LFO, 1 = manual, 2 = ENV-1

    // Mixer and filters
    float sourceMix = 0.5f; // 0 = VCO-1 only, 1 = VCO-2 only
    float hpf = 0.0f; // 0..1
    float cutoff = 1.0f; // 0..1
    float resonance = 0.0f; // 0..1
    OtaLadder::Slope slope = OtaLadder::Slope::dB24;
    float vcfEnvMod = 0.0f; // 0..1, full = 4 octaves (service adjustment 13)
    int vcfEnvSelect = 0; // 0 = ENV-1, 1 = ENV-2
    float vcfLfoMod = 0.0f; // 0..1
    float vcfKeyFollow = 0.0f; // 0..1.2 (0..120 %)

    // VCA
    float vcaLevel = 0.8f;
    int vcaLfoMod = 0; // 0..3

    // Envelopes
    Envelope::Params env1;
    Envelope::Params env2;
    bool env1Inverted = false;
};

/** Per-block modulation shared by all voices of a layer. */
struct LayerMod
{
    float lfo = 0.0f; // -1..1
    float pitchBendSemis = 0.0f; // applied to the VCOs selected for bend
    bool bendVco1 = true;
    bool bendVco2 = true;
    float bendVcfOctaves = 0.0f;
};

/**
    One voice: two VCOs, source mixer, HPF, OTA ladder VCF, VCA and two envelopes.
    The signal path follows the module board: VCO -> mix -> HPF -> VCF -> VCA.
*/
class Voice
{
public:
    void prepare (float sr) noexcept
    {
        sampleRate = sr;
        vco1.prepare (sr);
        vco2.prepare (sr);
        hpf.prepare (sr);
        vcf.prepare (sr);
        vcaCoupling.prepare (sr, 1.0f / (kTwoPi * 100000.0f * 1.0e-6f));
        env1.prepare (sr);
        env2.prepare (sr);
        glideCoef = 1.0f;
        gCv = std::tan (kPi * 1.0f / (kTwoPi * 20000.0f * 0.01e-6f) / sr);
        gMod = std::tan (kPi * 1.0f / (kTwoPi * 47000.0f * 0.01e-6f) / sr);
        gPwm = std::tan (kPi * 1.0f / (kTwoPi * 33000.0f * 0.01e-6f) / sr);
        reset();
    }

    void reset() noexcept
    {
        vco1.reset();
        vco2.reset (0.37f);
        hpf.reset();
        vcf.reset();
        vcaCoupling.reset();
        modLp.reset();
        pwmLp.reset();
        cv1Lp.reset();
        cv2Lp.reset();
        env1.reset();
        env2.reset();
    }

    /**
        Sets this voice's analogue character: fixed component tolerances drawn from the seed,
        and free-running pitch drift. amount 0 = ideal, 1 = typical vintage unit, 2 = worn.
    */
    void setAnalog (uint32_t seed, float amount) noexcept
    {
        if (seed != analogSeed || amount != analogAmount)
        {
            analogSeed = seed;
            analogAmount = amount;
            tol = VoiceTolerance::make (seed, amount);
            drift1.prepare (sampleRate, seed * 7u + 3u);
            drift2.prepare (sampleRate, seed * 13u + 5u);
        }
    }

    /**
        Portamento, as seconds per octave; 0 = off.

        On the interface board each key CV passes an op-amp (IC27/28) driving an IR3109 OTA cell
        into C41 0.1 uF, with the output fed back to the op-amp. The op-amp's error saturates, so
        the OTA delivers a constant current: the pitch slides at a constant rate (linear in
        octaves), and longer intervals take proportionally longer.
    */
    void setGlideTime (float secondsPerOctave) noexcept
    {
        glideCoef = secondsPerOctave <= 0.0f ? 1.0f : 0.0f;
        glideStep = secondsPerOctave <= 0.0f ? 0.0f : 12.0f / (secondsPerOctave * sampleRate);
    }

    void noteOn (int midiNote) noexcept
    {
        if (! isActive())
            needsSettle = true;
        note = midiNote;
        if (! hasPlayed || glideCoef >= 1.0f)
            currentPitch = static_cast<float> (midiNote);
        hasPlayed = true;
        env1.gateOn (static_cast<float> (midiNote));
        env2.gateOn (static_cast<float> (midiNote));
    }

    void noteOff() noexcept
    {
        env1.gateOff();
        env2.gateOff();
    }

    /** Instant release (Poly-2 behaviour, and voice stealing). */
    void kill() noexcept
    {
        env1.kill();
        env2.kill();
    }

    bool isActive() const noexcept { return env2.isActive(); }
    bool isReleasing() const noexcept { return env2.getStage() == Envelope::Stage::Release; }
    int getNote() const noexcept { return note; }

    float process (const VoiceParams& p, const LayerMod& m) noexcept
    {
        if (! env2.isActive() && ! env1.isActive())
            return 0.0f;

        auto e1p = p.env1, e2p = p.env2;
        for (auto* ep : { &e1p, &e2p })
        {
            ep->attackSec *= tol.envTimeScale;
            ep->decaySec *= tol.envTimeScale;
            ep->releaseSec *= tol.envTimeScale;
        }
        env1.setParams (e1p);
        env2.setParams (e2p);
        float e1 = env1.process();
        const float e2 = env2.process();
        if (p.env1Inverted)
            e1 = -e1;

        if (glideCoef >= 1.0f)
            currentPitch = static_cast<float> (note);
        else
            currentPitch += std::clamp (static_cast<float> (note) - currentPitch, -glideStep, glideStep);
        const float keyPitch = currentPitch;
        const float pitch1 = keyPitch + 0.01f * (tol.vco1Cents + drift1.process (analogAmount));
        const float pitch2 = keyPitch + 0.01f * (tol.vco2Cents + drift2.process (analogAmount));

        // VCO modulator: LFO + ENV-1 summed, routed to VCO-1, both or VCO-2.
        // IC19 integrates the OTA current with 47k || 0.01 uF: a 340 Hz low-pass (section 4).
        const float modOct = modLp.processLP (p.vcoLfoMod * kVcoLfoOctaves * m.lfo + p.vcoEnvMod * kVcoEnvOctaves * e1, gMod);
        const float mod1 = p.vcoModDest <= 1 ? modOct : 0.0f;
        const float mod2 = p.vcoModDest >= 1 ? modOct : 0.0f;

        // PWM: from square (0.5) towards a narrow pulse.
        float pwm = p.pwAmount;
        if (p.pwmSource == 0)
            pwm *= 0.5f * (m.lfo + 1.0f);
        else if (p.pwmSource == 2)
            pwm *= std::abs (e1);
        // IC21: 33k || 0.01 uF, a 480 Hz low-pass on the PWM voltage (section 5).
        pwm = pwmLp.processLP (pwm, gPwm);
        // Full PW narrows the low part ("space") to 30 us at C2 (service adjustment 11).
        const float pw = 0.5f + tol.pulseWidthOffset + (0.5f - Vco::kMinSpace) * std::clamp (pwm, 0.0f, 1.0f);
        vco1.setPulseWidth (pw);
        vco2.setPulseWidth (pw);

        // VCO-2 runs first: it is the cross-mod and its own pitch does not depend on VCO-1.
        float f2;
        if (p.vco2LowFreq)
            f2 = expMap (0.5f + p.vco2Semis / 72.0f, 0.1f, 30.0f) * std::exp2 (mod2);
        else
        {
            const float bend2 = m.bendVco2 ? m.pitchBendSemis : 0.0f;
            f2 = midiToHz (pitch2 + p.vco2Semis + p.vco2Fine + bend2 + 12.0f * cv2Lp.processLP (mod2, gCv));
        }
        vco2.setWave (p.vco2Wave);

        // VCO-1 pitch, with VCO-2 as exponential FM source (output of last sample).
        const float footOffset = 12.0f * static_cast<float> (p.vco1Range - 1);
        const float bend1 = m.bendVco1 ? m.pitchBendSemis : 0.0f;
        const float xmodOct = p.crossMod * kCrossModOctPerVolt * toVolts (p.vco2Wave, lastVco2);
        // Modulation and cross-mod are summed in IC1A, whose 0.01 uF (C1A) across ~20k makes an
        // 800 Hz low-pass before the exponential converter (section 1).
        const float f1 = midiToHz (pitch1 + footOffset + bend1 + 12.0f * cv1Lp.processLP (mod1 + xmodOct, gCv));
        vco1.setWave (p.vco1Wave);
        if (needsSettle)
            settleCoupling (p, f1, f2);
        const float o1 = vco1.process (f1);

        const float o2 = vco2.process (f2, p.vco2Sync && vco1.wrapped(), vco1.wrapFraction());
        lastVco2 = o2;

        // Waveform converter outputs in volts, as on the module board (section 2, 3).
        const float v1 = toVolts (p.vco1Wave, o1);
        const float v2 = toVolts (p.vco2Wave, o2);

        // Source mixer: two BA662 OTAs into IC24, crossfaded by SOURCE MIX (section 6).
        float x = circuit::SourceMixer::process (v1, 1.0f - p.sourceMix, v2, p.sourceMix);
        x = hpf.process (x, HighPass6::cutoffFor (p.hpf));

        // VCF cutoff CV in octaves around a base frequency.
        const float envForVcf = p.vcfEnvSelect == 0 ? e1 : e2;
        const float cutoffOct = p.cutoff * 10.0f // ~ 10 octaves of manual range
                                + p.vcfEnvMod * 4.0f * envForVcf
                                + p.vcfLfoMod * 1.0f * m.lfo
                                + p.vcfKeyFollow * (keyPitch - 60.0f) / 12.0f
                                + m.bendVcfOctaves + tol.cutoffOctaves;
        const float cutoffHz = kVcfBaseHz * std::exp2 (cutoffOct);
        const float k = kMaxResonance * p.resonance * tol.resonanceScale;
        const float y = vcf.process (x, cutoffHz, k,
                                     p.slope == OtaLadder::Slope::dB12 ? circuit::Ir3109::Output::Pole2
                                                                       : circuit::Ir3109::Output::Pole4);

        // VCA: BA662 with linear control from ENV-2 (section 10); LFO tremolo in four steps.
        const float trem = 1.0f + static_cast<float> (p.vcaLfoMod) * 0.15f * m.lfo;
        const float control = std::max (0.0f, e2 * p.vcaLevel * trem * tol.levelScale);
        return kOutputScale * circuit::OtaVca::process (vcaCoupling.process (y), control);
    }

    /**
        On the hardware the VCOs never stop, so the coupling capacitors after the mixer are always
        charged to the waveform's DC level (the converters output 0..10 V). This voice only runs
        while a note sounds, so before the first sample it measures the mixer's DC over at least
        one VCO period and presets the HPF to it, instead of letting a DC step through.
    */
    void settleCoupling (const VoiceParams& p, float f1, float f2) noexcept
    {
        needsSettle = false;
        Vco a = vco1, b = vco2;
        const float slowest = std::max (1.0f, std::min (f1, f2));
        const int n = std::clamp (static_cast<int> (2.0f * sampleRate / slowest), 64, static_cast<int> (0.05f * sampleRate));
        double sum = 0.0;
        for (int i = 0; i < n; ++i)
        {
            const float o1 = a.process (f1);
            const float o2 = b.process (f2, p.vco2Sync && a.wrapped(), a.wrapFraction());
            sum += circuit::SourceMixer::process (toVolts (p.vco1Wave, o1), 1.0f - p.sourceMix,
                                                  toVolts (p.vco2Wave, o2), p.sourceMix);
        }
        hpf.reset();
        hpf.preset (static_cast<float> (sum / n));
        vcf.reset();
        vcaCoupling.reset();
    }

    /** Converts a +/-1 VCO shape to the waveform converter's output voltage. */
    static float toVolts (Vco::Wave w, float shape) noexcept
    {
        switch (w)
        {
            case Vco::Wave::Saw: return -5.0f * (shape + 1.0f); // 0 .. -10 V ramp
            case Vco::Wave::Triangle:
            case Vco::Wave::Pulse:
            case Vco::Wave::Square: return 5.0f * (shape + 1.0f); // 0 .. +10 V
            case Vco::Wave::Sine:
            case Vco::Wave::Noise: return 5.0f * shape; // +/- 5 V
        }
        return 0.0f;
    }

    /** Lowest VCF cutoff (slider at 0). Placeholder until measured. */
    static constexpr float kVcfBaseHz = 15.0f;
    /** Resonance loop gain at full slider; 4 is the edge of self-oscillation. */
    static constexpr float kMaxResonance = 4.6f;
    /** Plugin output per volt at OUT A (3 Vpp full-level square = +/- 0.6). */
    static constexpr float kOutputScale = 0.4f;
    /** Service adjustment 10: CROSS MOD 5 with VCO-2's 10 V square moves VCO-1 three octaves,
        so full slider is 6 octaves per 10 V of VCO-2 output. */
    static constexpr float kCrossModOctPerVolt = 0.6f;
    /** Service adjustment 22: VCO LFO MOD 10 swings the VCO +/- 1 octave. */
    static constexpr float kVcoLfoOctaves = 1.0f;
    /** Service adjustment 8: VCO ENV MOD 10 with a full envelope moves the VCO 3 octaves. */
    static constexpr float kVcoEnvOctaves = 3.0f;

private:
    float sampleRate = 48000.0f;
    Vco vco1, vco2;
    circuit::OtaHighPass hpf;
    circuit::Ir3109 vcf;
    circuit::Coupling vcaCoupling; // C52A/C51A 1 uF into 100k
    OnePole modLp, pwmLp, cv1Lp, cv2Lp;
    float gCv = 0.0f, gMod = 0.0f, gPwm = 0.0f;
    Envelope env1, env2;
    int note = 60;
    float currentPitch = 60.0f;
    float glideCoef = 1.0f; // 1 = no portamento
    float glideStep = 0.0f; // semitones per sample
    VoiceTolerance tol;
    Drift drift1, drift2;
    uint32_t analogSeed = 0xffffffffu;
    float analogAmount = -1.0f;
    float lastVco2 = 0.0f;
    bool hasPlayed = false;
    bool needsSettle = true;
};
} // namespace artinod
