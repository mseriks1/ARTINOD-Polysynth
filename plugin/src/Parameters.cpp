#include "Parameters.h"

namespace artinod::params
{
namespace
{
using APF = juce::AudioParameterFloat;
using APC = juce::AudioParameterChoice;
using APB = juce::AudioParameterBool;
using Range = juce::NormalisableRange<float>;
using Layout = juce::AudioProcessorValueTreeState::ParameterLayout;

juce::ParameterID pid (const juce::String& id) { return { id, 1 }; }

/** Panel-style display: 0.0 .. 10.0, as printed next to the original sliders. */
juce::AudioParameterFloatAttributes panelScale()
{
    return juce::AudioParameterFloatAttributes().withStringFromValueFunction (
        [] (float v, int) { return juce::String (v * 10.0f, 1); });
}

juce::AudioParameterFloatAttributes withUnit (const char* unit, int decimals)
{
    return juce::AudioParameterFloatAttributes().withStringFromValueFunction (
        [unit, decimals] (float v, int) { return juce::String (v, decimals) + unit; });
}

void addLayer (Layout& l, const juce::String& p, const juce::String& n)
{
    auto pct = [&] (const char* id, const char* name, float def) {
        l.add (std::make_unique<APF> (pid (p + id), n + name, Range (0.0f, 1.0f), def, panelScale()));
    };
    auto choice = [&] (const char* id, const char* name, juce::StringArray items, int def) {
        l.add (std::make_unique<APC> (pid (p + id), n + name, items, def));
    };
    auto toggle = [&] (const char* id, const char* name, bool def) {
        l.add (std::make_unique<APB> (pid (p + id), n + name, def));
    };

    choice ("vco1Range", "VCO-1 Range", { "16'", "8'", "4'", "2'" }, 1);
    choice ("vco1Wave", "VCO-1 Wave", { "Triangle", "Saw", "Pulse", "Square" }, 1);
    pct ("crossMod", "Cross Mod", 0.0f);

    l.add (std::make_unique<APF> (pid (p + "vco2Range"), n + "VCO-2 Range", Range (-12.0f, 24.0f, 1.0f), 0.0f, withUnit (" st", 0)));
    l.add (std::make_unique<APF> (pid (p + "vco2Fine"), n + "VCO-2 Fine", Range (-50.0f, 50.0f), 6.0f, withUnit (" ct", 0)));
    toggle ("vco2Low", "VCO-2 Low Freq", false);
    toggle ("vco2Sync", "VCO-2 Sync", false);
    choice ("vco2Wave", "VCO-2 Wave", { "Sine", "Saw", "Pulse", "Noise" }, 1);

    pct ("vcoLfoMod", "VCO LFO Mod", 0.0f);
    pct ("vcoEnvMod", "VCO ENV Mod", 0.0f);
    choice ("vcoModDest", "VCO Mod Dest", { "VCO-1", "Both", "VCO-2" }, 1);
    pct ("pwAmount", "Pulse Width", 0.0f);
    choice ("pwmSource", "PWM Source", { "LFO", "Manual", "ENV-1" }, 1);

    pct ("sourceMix", "Source Mix", 0.5f);
    pct ("hpf", "HPF Cutoff", 0.0f);
    pct ("cutoff", "VCF Cutoff", 0.75f);
    pct ("resonance", "VCF Resonance", 0.0f);
    choice ("slope", "VCF Slope", { "-12 dB", "-24 dB" }, 1);
    pct ("vcfEnvMod", "VCF ENV Mod", 0.3f);
    choice ("vcfEnvSel", "VCF ENV Select", { "ENV-1", "ENV-2" }, 0);
    pct ("vcfLfoMod", "VCF LFO Mod", 0.0f);
    l.add (std::make_unique<APF> (pid (p + "vcfKeyFollow"), n + "VCF Key Follow", Range (0.0f, 1.2f), 0.0f, withUnit (" x", 2)));

    pct ("vcaLevel", "VCA Level", 0.8f);
    choice ("vcaLfoMod", "VCA LFO Mod", { "0", "1", "2", "3" }, 0);

    pct ("env1A", "ENV-1 Attack", 0.0f);
    pct ("env1D", "ENV-1 Decay", 0.45f);
    pct ("env1S", "ENV-1 Sustain", 0.3f);
    pct ("env1R", "ENV-1 Release", 0.4f);
    toggle ("env1Kf", "ENV-1 Key Follow", false);
    toggle ("env1Inv", "ENV-1 Invert", false);
    pct ("env2A", "ENV-2 Attack", 0.0f);
    pct ("env2D", "ENV-2 Decay", 0.45f);
    pct ("env2S", "ENV-2 Sustain", 0.8f);
    pct ("env2R", "ENV-2 Release", 0.4f);
    toggle ("env2Kf", "ENV-2 Key Follow", false);

    choice ("lfoWave", "LFO Wave", { "Sine", "Ramp Down", "Square", "Random" }, 0);
    pct ("lfoRate", "LFO Rate", 0.5f);
    pct ("lfoDelay", "LFO Delay", 0.0f);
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

std::atomic<float>* get (juce::AudioProcessorValueTreeState& s, const juce::String& id)
{
    auto* p = s.getRawParameterValue (id);
    jassert (p != nullptr);
    return p;
}

int idx (const std::atomic<float>* a) { return (int) std::lround (a->load()); }
bool on (const std::atomic<float>* a) { return a->load() > 0.5f; }

/**
    The module controller stores every slider as one byte in its RAM and sends it to the voices
    through an 8-bit D/A converter and sample & holds (MOD-CON block diagram, service notes p. 7).
    So each continuous control has 256 steps over its range.
*/
float q8 (const std::atomic<float>* a, float lo = 0.0f, float hi = 1.0f)
{
    const float n = std::clamp ((a->load() - lo) / (hi - lo), 0.0f, 1.0f);
    return lo + (hi - lo) * std::round (n * 255.0f) / 255.0f;
}
} // namespace

const juce::StringArray& layerParamSuffixes()
{
    static const juce::StringArray s { "vco1Range", "vco1Wave", "crossMod", "vco2Range", "vco2Fine", "vco2Low",
                                       "vco2Sync", "vco2Wave", "vcoLfoMod", "vcoEnvMod", "vcoModDest", "pwAmount",
                                       "pwmSource", "sourceMix", "hpf", "cutoff", "resonance", "slope",
                                       "vcfEnvMod", "vcfEnvSel", "vcfLfoMod", "vcfKeyFollow", "vcaLevel",
                                       "vcaLfoMod", "env1A", "env1D", "env1S", "env1R", "env1Kf", "env1Inv",
                                       "env2A", "env2D", "env2S", "env2R", "env2Kf", "lfoWave", "lfoRate",
                                       "lfoDelay" };
    return s;
}

Layout createLayout()
{
    Layout l;
    addLayer (l, kUpperPrefix, "Upper ");
    addLayer (l, kLowerPrefix, "Lower ");

    l.add (std::make_unique<APC> (pid ("keyMode"), "Key Mode", juce::StringArray { "Whole", "Dual", "Split" }, 0));
    l.add (std::make_unique<APF> (pid ("splitPoint"), "Split Point", Range (36.0f, 96.0f, 1.0f), 60.0f,
                                  juce::AudioParameterFloatAttributes().withStringFromValueFunction (
                                      [] (float v, int) { return juce::MidiMessage::getMidiNoteName ((int) v, true, true, 4); })));
    l.add (std::make_unique<APF> (pid ("balance"), "Balance", Range (-1.0f, 1.0f), 0.0f, withUnit ("", 2)));
    l.add (std::make_unique<APC> (pid ("assignMode"), "Assign Mode", juce::StringArray { "Poly 1", "Poly 2", "Unison", "Solo" }, 0));
    l.add (std::make_unique<APB> (pid ("holdUpper"), "Hold Upper", false));
    l.add (std::make_unique<APB> (pid ("holdLower"), "Hold Lower", false));
    l.add (std::make_unique<APC> (pid ("portaMode"), "Portamento Mode", juce::StringArray { "Off", "Upper", "All" }, 0));
    l.add (std::make_unique<APF> (pid ("portamento"), "Portamento", Range (0.0f, 1.0f), 0.3f, panelScale()));

    l.add (std::make_unique<APB> (pid ("arpOn"), "Arpeggio", false));
    l.add (std::make_unique<APC> (pid ("arpMode"), "Arp Mode", juce::StringArray { "Up", "Down", "Up & Down", "Random" }, 0));
    l.add (std::make_unique<APC> (pid ("arpRange"), "Arp Range", juce::StringArray { "1", "2", "3", "4" }, 0));
    l.add (std::make_unique<APF> (pid ("arpRate"), "Arp Rate", Range (0.0f, 1.0f), 0.5f, panelScale()));
    l.add (std::make_unique<APC> (pid ("arpSync"), "Arp Clock", juce::StringArray { "Internal", "1/4", "1/8", "1/8T", "1/16" }, 0));

    l.add (std::make_unique<APB> (pid ("bendVco1"), "Bend VCO-1", true));
    l.add (std::make_unique<APB> (pid ("bendVco2"), "Bend VCO-2", true));
    l.add (std::make_unique<APF> (pid ("bendVcoRange"), "Bend VCO Range", Range (0.0f, 12.0f, 1.0f), 2.0f, withUnit (" st", 0)));
    l.add (std::make_unique<APF> (pid ("bendVcf"), "Bend VCF", Range (0.0f, 1.0f), 0.0f, panelScale()));
    l.add (std::make_unique<APF> (pid ("drift"), "Analog Drift", Range (0.0f, 1.0f), 0.5f, panelScale()));
    l.add (std::make_unique<APF> (pid ("masterVolume"), "Volume", Range (0.0f, 1.0f), 0.7f, panelScale()));
    return l;
}

LayerParams::LayerParams (juce::AudioProcessorValueTreeState& s, const juce::String& p)
{
    vco1Range = get (s, p + "vco1Range");
    vco1Wave = get (s, p + "vco1Wave");
    crossMod = get (s, p + "crossMod");
    vco2Range = get (s, p + "vco2Range");
    vco2Fine = get (s, p + "vco2Fine");
    vco2Low = get (s, p + "vco2Low");
    vco2Sync = get (s, p + "vco2Sync");
    vco2Wave = get (s, p + "vco2Wave");
    vcoLfoMod = get (s, p + "vcoLfoMod");
    vcoEnvMod = get (s, p + "vcoEnvMod");
    vcoModDest = get (s, p + "vcoModDest");
    pwAmount = get (s, p + "pwAmount");
    pwmSource = get (s, p + "pwmSource");
    sourceMix = get (s, p + "sourceMix");
    hpf = get (s, p + "hpf");
    cutoff = get (s, p + "cutoff");
    resonance = get (s, p + "resonance");
    slope = get (s, p + "slope");
    vcfEnvMod = get (s, p + "vcfEnvMod");
    vcfEnvSel = get (s, p + "vcfEnvSel");
    vcfLfoMod = get (s, p + "vcfLfoMod");
    vcfKeyFollow = get (s, p + "vcfKeyFollow");
    vcaLevel = get (s, p + "vcaLevel");
    vcaLfoMod = get (s, p + "vcaLfoMod");
    env1A = get (s, p + "env1A");
    env1D = get (s, p + "env1D");
    env1S = get (s, p + "env1S");
    env1R = get (s, p + "env1R");
    env1Kf = get (s, p + "env1Kf");
    env1Inv = get (s, p + "env1Inv");
    env2A = get (s, p + "env2A");
    env2D = get (s, p + "env2D");
    env2S = get (s, p + "env2S");
    env2R = get (s, p + "env2R");
    env2Kf = get (s, p + "env2Kf");
    lfoWave = get (s, p + "lfoWave");
    lfoRate = get (s, p + "lfoRate");
    lfoDelay = get (s, p + "lfoDelay");
}

void LayerParams::fill (VoiceParams& p) const noexcept
{
    p.vco1Range = idx (vco1Range);
    p.vco1Wave = vco1WaveFromIndex (idx (vco1Wave));
    p.crossMod = q8 (crossMod);
    p.vco2Semis = vco2Range->load();
    p.vco2Fine = q8 (vco2Fine, -50.0f, 50.0f) * 0.01f;
    p.vco2LowFreq = on (vco2Low);
    p.vco2Sync = on (vco2Sync);
    p.vco2Wave = vco2WaveFromIndex (idx (vco2Wave));
    p.vcoLfoMod = q8 (vcoLfoMod);
    p.vcoEnvMod = q8 (vcoEnvMod);
    p.vcoModDest = idx (vcoModDest);
    p.pwAmount = q8 (pwAmount);
    p.pwmSource = idx (pwmSource);
    p.sourceMix = q8 (sourceMix);
    p.hpf = q8 (hpf);
    p.cutoff = q8 (cutoff);
    p.resonance = q8 (resonance);
    p.slope = idx (slope) == 0 ? OtaLadder::Slope::dB12 : OtaLadder::Slope::dB24;
    p.vcfEnvMod = q8 (vcfEnvMod);
    p.vcfEnvSelect = idx (vcfEnvSel);
    p.vcfLfoMod = q8 (vcfLfoMod);
    p.vcfKeyFollow = q8 (vcfKeyFollow, 0.0f, 1.2f);
    p.vcaLevel = q8 (vcaLevel);
    p.vcaLfoMod = idx (vcaLfoMod);

    p.env1.attackSec = Envelope::attackSliderToSeconds (q8 (env1A));
    p.env1.decaySec = Envelope::sliderToSeconds (q8 (env1D));
    p.env1.sustain = q8 (env1S);
    p.env1.releaseSec = Envelope::sliderToSeconds (q8 (env1R));
    p.env1.keyFollow = on (env1Kf) ? 1.0f : 0.0f;
    p.env1Inverted = on (env1Inv);
    p.env2.attackSec = Envelope::attackSliderToSeconds (q8 (env2A));
    p.env2.decaySec = Envelope::sliderToSeconds (q8 (env2D));
    p.env2.sustain = q8 (env2S);
    p.env2.releaseSec = Envelope::sliderToSeconds (q8 (env2R));
    p.env2.keyFollow = on (env2Kf) ? 1.0f : 0.0f;
}

void LayerParams::applyLfo (Lfo& lfo) const noexcept
{
    lfo.setWave (static_cast<Lfo::Wave> (idx (lfoWave)));
    lfo.setRate (expMap (q8 (lfoRate), Lfo::kMinHz, Lfo::kMaxHz));
    lfo.setDelay (q8 (lfoDelay) * Lfo::kMaxDelaySec);
}

GlobalParams::GlobalParams (juce::AudioProcessorValueTreeState& s)
{
    keyMode = get (s, "keyMode");
    splitPoint = get (s, "splitPoint");
    balance = get (s, "balance");
    assignMode = get (s, "assignMode");
    holdUpper = get (s, "holdUpper");
    holdLower = get (s, "holdLower");
    portaMode = get (s, "portaMode");
    portamento = get (s, "portamento");
    arpOn = get (s, "arpOn");
    arpMode = get (s, "arpMode");
    arpRange = get (s, "arpRange");
    arpRate = get (s, "arpRate");
    arpSync = get (s, "arpSync");
    bendVco1 = get (s, "bendVco1");
    bendVco2 = get (s, "bendVco2");
    bendVcoRange = get (s, "bendVcoRange");
    bendVcf = get (s, "bendVcf");
    drift = get (s, "drift");
    masterVolume = get (s, "masterVolume");
}
} // namespace artinod::params
