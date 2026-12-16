#include "Parameters.h"

namespace artinod::params
{
namespace
{
using APF = juce::AudioParameterFloat;
using APC = juce::AudioParameterChoice;
using APB = juce::AudioParameterBool;
using Range = juce::NormalisableRange<float>;

std::unique_ptr<APF> pct (const char* id, const char* name, float def)
{
    return std::make_unique<APF> (juce::ParameterID { id, 1 }, name, Range (0.0f, 1.0f), def);
}

std::unique_ptr<APC> choice (const char* id, const char* name, juce::StringArray items, int def)
{
    return std::make_unique<APC> (juce::ParameterID { id, 1 }, name, items, def);
}

std::unique_ptr<APB> toggle (const char* id, const char* name, bool def)
{
    return std::make_unique<APB> (juce::ParameterID { id, 1 }, name, def);
}

Vco::Wave vco1WaveFromIndex (int i)
{
    static constexpr Vco::Wave w[] { Vco::Wave::Triangle, Vco::Wave::Saw, Vco::Wave::Pulse, Vco::Wave::Square };
    return w[std::clamp (i, 0, 3)];
}

Vco::Wave vco2WaveFromIndex (int i)
{
    static constexpr Vco::Wave w[] { Vco::Wave::Sine, Vco::Wave::Saw, Vco::Wave::Pulse, Vco::Wave::Noise };
    return w[std::clamp (i, 0, 3)];
}
} // namespace

juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;

    // VCO-1
    l.add (choice ("vco1Range", "VCO-1 Range", { "16'", "8'", "4'", "2'" }, 1));
    l.add (choice ("vco1Wave", "VCO-1 Wave", { "Triangle", "Saw", "Pulse", "Square" }, 1));
    l.add (pct ("crossMod", "Cross Mod", 0.0f));

    // VCO-2: range in semitone steps (-12..+24 around 8'), like the stepped range knob.
    l.add (std::make_unique<APF> (juce::ParameterID { "vco2Range", 1 }, "VCO-2 Range", Range (-12.0f, 24.0f, 1.0f), 0.0f));
    l.add (std::make_unique<APF> (juce::ParameterID { "vco2Fine", 1 }, "VCO-2 Fine", Range (-50.0f, 50.0f), 0.0f));
    l.add (toggle ("vco2Low", "VCO-2 Low Freq", false));
    l.add (toggle ("vco2Sync", "VCO-2 Sync", false));
    l.add (choice ("vco2Wave", "VCO-2 Wave", { "Sine", "Saw", "Pulse", "Noise" }, 1));

    // VCO modulator
    l.add (pct ("vcoLfoMod", "VCO LFO Mod", 0.0f));
    l.add (pct ("vcoEnvMod", "VCO ENV Mod", 0.0f));
    l.add (choice ("vcoModDest", "VCO Mod Dest", { "VCO-1", "Both", "VCO-2" }, 1));
    l.add (pct ("pwAmount", "Pulse Width", 0.0f));
    l.add (choice ("pwmSource", "PWM Source", { "LFO", "Manual", "ENV-1" }, 1));

    // Mixer, HPF, VCF
    l.add (pct ("sourceMix", "Source Mix", 0.0f));
    l.add (pct ("hpf", "HPF Cutoff", 0.0f));
    l.add (pct ("cutoff", "VCF Cutoff", 0.75f));
    l.add (pct ("resonance", "VCF Resonance", 0.0f));
    l.add (choice ("slope", "VCF Slope", { "-12 dB", "-24 dB" }, 1));
    l.add (pct ("vcfEnvMod", "VCF ENV Mod", 0.3f));
    l.add (choice ("vcfEnvSel", "VCF ENV Select", { "ENV-1", "ENV-2" }, 0));
    l.add (pct ("vcfLfoMod", "VCF LFO Mod", 0.0f));
    l.add (std::make_unique<APF> (juce::ParameterID { "vcfKeyFollow", 1 }, "VCF Key Follow", Range (0.0f, 1.2f), 0.0f));

    // VCA
    l.add (pct ("vcaLevel", "VCA Level", 0.8f));
    l.add (choice ("vcaLfoMod", "VCA LFO Mod", { "0", "1", "2", "3" }, 0));

    // Envelopes: sliders 0..1, mapped to 1 ms .. 5 s
    l.add (pct ("env1A", "ENV-1 Attack", 0.0f));
    l.add (pct ("env1D", "ENV-1 Decay", 0.45f));
    l.add (pct ("env1S", "ENV-1 Sustain", 0.3f));
    l.add (pct ("env1R", "ENV-1 Release", 0.4f));
    l.add (toggle ("env1Kf", "ENV-1 Key Follow", false));
    l.add (toggle ("env1Inv", "ENV-1 Invert", false));
    l.add (pct ("env2A", "ENV-2 Attack", 0.0f));
    l.add (pct ("env2D", "ENV-2 Decay", 0.45f));
    l.add (pct ("env2S", "ENV-2 Sustain", 0.8f));
    l.add (pct ("env2R", "ENV-2 Release", 0.4f));
    l.add (toggle ("env2Kf", "ENV-2 Key Follow", false));

    // LFO
    l.add (choice ("lfoWave", "LFO Wave", { "Sine", "Ramp Down", "Square", "Random" }, 0));
    l.add (pct ("lfoRate", "LFO Rate", 0.5f));
    l.add (pct ("lfoDelay", "LFO Delay", 0.0f));

    // Performance
    l.add (choice ("assignMode", "Assign Mode", { "Poly 1", "Poly 2", "Unison", "Solo" }, 0));
    l.add (pct ("portamento", "Portamento", 0.0f));
    l.add (toggle ("hold", "Hold", false));
    l.add (toggle ("bendVco1", "Bend VCO-1", true));
    l.add (toggle ("bendVco2", "Bend VCO-2", true));
    l.add (std::make_unique<APF> (juce::ParameterID { "bendVcoRange", 1 }, "Bend VCO Range", Range (0.0f, 12.0f, 1.0f), 2.0f));
    l.add (pct ("bendVcf", "Bend VCF", 0.0f));
    l.add (pct ("drift", "Analog Drift", 0.5f));
    l.add (pct ("masterVolume", "Volume", 0.7f));
    return l;
}

ParamPointers::ParamPointers (juce::AudioProcessorValueTreeState& s) : apvts (s)
{
    vco1Range = get ("vco1Range");
    vco1Wave = get ("vco1Wave");
    crossMod = get ("crossMod");
    vco2Range = get ("vco2Range");
    vco2Fine = get ("vco2Fine");
    vco2Low = get ("vco2Low");
    vco2Sync = get ("vco2Sync");
    vco2Wave = get ("vco2Wave");
    vcoLfoMod = get ("vcoLfoMod");
    vcoEnvMod = get ("vcoEnvMod");
    vcoModDest = get ("vcoModDest");
    pwAmount = get ("pwAmount");
    pwmSource = get ("pwmSource");
    sourceMix = get ("sourceMix");
    hpf = get ("hpf");
    cutoff = get ("cutoff");
    resonance = get ("resonance");
    slope = get ("slope");
    vcfEnvMod = get ("vcfEnvMod");
    vcfEnvSel = get ("vcfEnvSel");
    vcfLfoMod = get ("vcfLfoMod");
    vcfKeyFollow = get ("vcfKeyFollow");
    vcaLevel = get ("vcaLevel");
    vcaLfoMod = get ("vcaLfoMod");
    env1A = get ("env1A");
    env1D = get ("env1D");
    env1S = get ("env1S");
    env1R = get ("env1R");
    env1Kf = get ("env1Kf");
    env1Inv = get ("env1Inv");
    env2A = get ("env2A");
    env2D = get ("env2D");
    env2S = get ("env2S");
    env2R = get ("env2R");
    env2Kf = get ("env2Kf");
    lfoWave = get ("lfoWave");
    lfoRate = get ("lfoRate");
    lfoDelay = get ("lfoDelay");
    assignMode = get ("assignMode");
    portamento = get ("portamento");
    hold = get ("hold");
    bendVco1 = get ("bendVco1");
    bendVco2 = get ("bendVco2");
    bendVcoRange = get ("bendVcoRange");
    bendVcf = get ("bendVcf");
    drift = get ("drift");
    masterVolume = get ("masterVolume");
}

std::atomic<float>* ParamPointers::get (const char* id) const
{
    auto* p = apvts.getRawParameterValue (id);
    jassert (p != nullptr);
    return p;
}

void ParamPointers::fill (VoiceParams& p) const noexcept
{
    auto idx = [] (const std::atomic<float>* a) { return (int) std::lround (a->load()); };
    auto on = [] (const std::atomic<float>* a) { return a->load() > 0.5f; };

    p.vco1Range = idx (vco1Range);
    p.vco1Wave = vco1WaveFromIndex (idx (vco1Wave));
    p.crossMod = crossMod->load();
    p.vco2Semis = vco2Range->load();
    p.vco2Fine = vco2Fine->load() * 0.01f;
    p.vco2LowFreq = on (vco2Low);
    p.vco2Sync = on (vco2Sync);
    p.vco2Wave = vco2WaveFromIndex (idx (vco2Wave));
    p.vcoLfoMod = vcoLfoMod->load();
    p.vcoEnvMod = vcoEnvMod->load();
    p.vcoModDest = idx (vcoModDest);
    p.pwAmount = pwAmount->load();
    p.pwmSource = idx (pwmSource);
    p.sourceMix = sourceMix->load();
    p.hpf = hpf->load();
    p.cutoff = cutoff->load();
    p.resonance = resonance->load();
    p.slope = idx (slope) == 0 ? OtaLadder::Slope::dB12 : OtaLadder::Slope::dB24;
    p.vcfEnvMod = vcfEnvMod->load();
    p.vcfEnvSelect = idx (vcfEnvSel);
    p.vcfLfoMod = vcfLfoMod->load();
    p.vcfKeyFollow = vcfKeyFollow->load();
    p.vcaLevel = vcaLevel->load();
    p.vcaLfoMod = idx (vcaLfoMod);

    p.env1.attackSec = Envelope::sliderToSeconds (env1A->load());
    p.env1.decaySec = Envelope::sliderToSeconds (env1D->load());
    p.env1.sustain = env1S->load();
    p.env1.releaseSec = Envelope::sliderToSeconds (env1R->load());
    p.env1.keyFollow = on (env1Kf) ? 1.0f : 0.0f;
    p.env1Inverted = on (env1Inv);
    p.env2.attackSec = Envelope::sliderToSeconds (env2A->load());
    p.env2.decaySec = Envelope::sliderToSeconds (env2D->load());
    p.env2.sustain = env2S->load();
    p.env2.releaseSec = Envelope::sliderToSeconds (env2R->load());
    p.env2.keyFollow = on (env2Kf) ? 1.0f : 0.0f;
}
} // namespace artinod::params
