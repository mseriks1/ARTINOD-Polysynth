#pragma once

#include "Parameters.h"

#include <artinod/Layer.h>
#include <juce_audio_utils/juce_audio_utils.h>

class PolysynthProcessor final : public juce::AudioProcessor
{
public:
    PolysynthProcessor();

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 5.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

private:
    void handleMidi (const juce::MidiMessage& m);
    void updateBlockParameters();

    artinod::params::ParamPointers ptrs;
    artinod::Layer layer;
    artinod::VoiceParams voiceParams;
    artinod::LayerMod layerMod;
    juce::SmoothedValue<float> volume;
    float pitchWheel = 0.0f; // -1..1
    bool sustainPedal = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PolysynthProcessor)
};
