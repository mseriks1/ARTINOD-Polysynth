#pragma once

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
    float vco2Fine = 0.0f; // -0.5..+0.5 semitone
    bool vco2LowFreq = false; // LOW range: sub-audio, ignores keyboard
    bool vco2Sync = false;
    Vco::Wave vco2Wave = Vco::Wave::Saw; // Sine, Saw, Pulse, Noise

    // VCO modulator
    float vcoLfoMod = 0.0f; // 0..1, full = +/- 2 octaves (service adjustment 22)
    float vcoEnvMod = 0.0f; // 0..1, ENV-1 to pitch
    int vcoModDest = 1; // 0 = VCO-1, 1 = both, 2 = VCO-2
    float pwAmount = 0.0f; // 0..1
    int pwmSource = 1; // 0 = LFO, 1 = manual, 2 = ENV-1

    // Mixer and filters
    float sourceMix = 0.0f; // 0 = VCO-1 only, 1 = VCO-2 only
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
        env1.prepare (sr);
        env2.prepare (sr);
        glideCoef = 1.0f;
        reset();
    }

    void reset() noexcept
    {
        vco1.reset();
        vco2.reset (0.37f);
        hpf.reset();
        vcf.reset();
        env1.reset();
        env2.reset();
    }

    /** Per-voice calibration error, like the residual after computune (cents). */
    void setDetuneCents (float c) noexcept { detuneCents = c; }

    /** Portamento time in seconds; 0 = off. */
    void setGlideTime (float seconds) noexcept
    {
        glideCoef = seconds <= 0.0f ? 1.0f : 1.0f - std::exp (-1.0f / (seconds * sampleRate));
    }

    void noteOn (int midiNote) noexcept
    {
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

        env1.setParams (p.env1);
        env2.setParams (p.env2);
        float e1 = env1.process();
        const float e2 = env2.process();
        if (p.env1Inverted)
            e1 = -e1;

        currentPitch += (static_cast<float> (note) - currentPitch) * glideCoef;
        const float keyPitch = currentPitch + detuneCents * 0.01f;

        // VCO modulator: LFO + ENV-1 summed, routed to VCO-1, both or VCO-2.
        const float modOct = p.vcoLfoMod * 2.0f * m.lfo + p.vcoEnvMod * 4.0f * e1;
        const float mod1 = p.vcoModDest <= 1 ? modOct : 0.0f;
        const float mod2 = p.vcoModDest >= 1 ? modOct : 0.0f;

        // PWM: from square (0.5) towards a narrow pulse.
        float pwm = p.pwAmount;
        if (p.pwmSource == 0)
            pwm *= 0.5f * (m.lfo + 1.0f);
        else if (p.pwmSource == 2)
            pwm *= std::abs (e1);
        const float pw = 0.5f - 0.45f * std::clamp (pwm, 0.0f, 1.0f);
        vco1.setPulseWidth (pw);
        vco2.setPulseWidth (pw);

        // VCO-2 runs first: it is the cross-mod and its own pitch does not depend on VCO-1.
        float f2;
        if (p.vco2LowFreq)
            f2 = expMap (0.5f + p.vco2Semis / 72.0f, 0.1f, 30.0f) * std::exp2 (mod2);
        else
        {
            const float bend2 = m.bendVco2 ? m.pitchBendSemis : 0.0f;
            f2 = midiToHz (keyPitch + p.vco2Semis + p.vco2Fine + bend2 + 12.0f * mod2);
        }
        vco2.setWave (p.vco2Wave);

        // VCO-1 pitch, with VCO-2 as exponential FM source (output of last sample).
        const float footOffset = 12.0f * static_cast<float> (p.vco1Range - 1);
        const float bend1 = m.bendVco1 ? m.pitchBendSemis : 0.0f;
        const float xmodOct = p.crossMod * kCrossModOctaves * lastVco2;
        const float f1 = midiToHz (keyPitch + footOffset + bend1 + 12.0f * (mod1 + xmodOct));
        vco1.setWave (p.vco1Wave);
        const float o1 = vco1.process (f1);

        const float o2 = vco2.process (f2, p.vco2Sync && vco1.wrapped(), vco1.wrapFraction());
        lastVco2 = o2;

        // Source mixer: equal-sum crossfade.
        float x = (1.0f - p.sourceMix) * o1 + p.sourceMix * o2;
        x = hpf.process (x, p.hpf);

        // VCF cutoff CV in octaves around a base frequency.
        const float envForVcf = p.vcfEnvSelect == 0 ? e1 : e2;
        const float cutoffOct = p.cutoff * 10.0f // ~ 10 octaves of manual range
                                + p.vcfEnvMod * 4.0f * envForVcf
                                + p.vcfLfoMod * 1.0f * m.lfo
                                + p.vcfKeyFollow * (keyPitch - 60.0f) / 12.0f
                                + m.bendVcfOctaves;
        const float cutoffHz = kVcfBaseHz * std::exp2 (cutoffOct);
        vcf.setSlope (p.slope);
        const float y = vcf.process (x * 0.7f, cutoffHz, p.resonance);

        // VCA: ENV-2 times level, LFO tremolo in four steps, gentle OTA saturation.
        const float trem = 1.0f + static_cast<float> (p.vcaLfoMod) * 0.15f * m.lfo;
        const float gain = e2 * p.vcaLevel * trem;
        return fastTanh (y * gain * 1.2f) * 0.8f;
    }

    /** Lowest VCF cutoff (slider at 0). Placeholder until measured. */
    static constexpr float kVcfBaseHz = 15.0f;
    /** Cross-mod depth at full slider in octaves per unit of VCO-2 output. To be calibrated. */
    static constexpr float kCrossModOctaves = 4.0f;

private:
    float sampleRate = 48000.0f;
    Vco vco1, vco2;
    HighPass6 hpf;
    OtaLadder vcf;
    Envelope env1, env2;
    int note = 60;
    float currentPitch = 60.0f;
    float glideCoef = 1.0f;
    float detuneCents = 0.0f;
    float lastVco2 = 0.0f;
    bool hasPlayed = false;
};
} // namespace artinod
