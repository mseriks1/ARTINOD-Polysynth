#pragma once

#include <artinod/Voice.h>
#include <juce_audio_processors/juce_audio_processors.h>

namespace artinod::params
{
juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

/** Cached raw pointers into the value tree, read once per block on the audio thread. */
struct ParamPointers
{
    explicit ParamPointers (juce::AudioProcessorValueTreeState& state);

    /** Converts the current parameter values into the DSP structure. */
    void fill (VoiceParams& p) const noexcept;

    std::atomic<float>* get (const char* id) const;

    juce::AudioProcessorValueTreeState& apvts;
    std::atomic<float>*vco1Range, *vco1Wave, *crossMod, *vco2Range, *vco2Fine, *vco2Low, *vco2Sync, *vco2Wave,
        *vcoLfoMod, *vcoEnvMod, *vcoModDest, *pwAmount, *pwmSource, *sourceMix, *hpf, *cutoff, *resonance, *slope,
        *vcfEnvMod, *vcfEnvSel, *vcfLfoMod, *vcfKeyFollow, *vcaLevel, *vcaLfoMod, *env1A, *env1D, *env1S, *env1R,
        *env1Kf, *env1Inv, *env2A, *env2D, *env2S, *env2R, *env2Kf, *lfoWave, *lfoRate, *lfoDelay, *assignMode,
        *portamento, *hold, *bendVco1, *bendVco2, *bendVcoRange, *bendVcf, *drift, *masterVolume;
};
} // namespace artinod::params
