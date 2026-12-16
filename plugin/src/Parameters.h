#pragma once

#include <artinod/Synth.h>
#include <juce_audio_processors/juce_audio_processors.h>

namespace artinod::params
{
/** Parameter IDs are permanent once released: hosts store automation and sessions by ID. */
inline constexpr const char* kUpperPrefix = "u_";
inline constexpr const char* kLowerPrefix = "l_";

juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

/** Pointers to the patch parameters of one layer. */
struct LayerParams
{
    LayerParams (juce::AudioProcessorValueTreeState& state, const juce::String& prefix);

    void fill (VoiceParams& p) const noexcept;
    void applyLfo (Lfo& lfo) const noexcept;

    std::atomic<float>*vco1Range, *vco1Wave, *crossMod, *vco2Range, *vco2Fine, *vco2Low, *vco2Sync, *vco2Wave,
        *vcoLfoMod, *vcoEnvMod, *vcoModDest, *pwAmount, *pwmSource, *sourceMix, *hpf, *cutoff, *resonance, *slope,
        *vcfEnvMod, *vcfEnvSel, *vcfLfoMod, *vcfKeyFollow, *vcaLevel, *vcaLfoMod, *env1A, *env1D, *env1S, *env1R,
        *env1Kf, *env1Inv, *env2A, *env2D, *env2S, *env2R, *env2Kf, *lfoWave, *lfoRate, *lfoDelay;
};

/** Pointers to the performance (non-patch) parameters. */
struct GlobalParams
{
    explicit GlobalParams (juce::AudioProcessorValueTreeState& state);

    std::atomic<float>*keyMode, *splitPoint, *balance, *assignMode, *holdUpper, *holdLower, *portaMode, *portamento,
        *arpOn, *arpMode, *arpRange, *arpRate, *arpSync, *bendVco1, *bendVco2, *bendVcoRange, *bendVcf, *drift,
        *masterVolume;
};

/** Patch parameter suffixes, in panel order; used by the editor and by tests. */
const juce::StringArray& layerParamSuffixes();
} // namespace artinod::params
