#pragma once

#include "Parameters.h"
#include "Presets.h"

#include <artinod/Synth.h>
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

    // Host program list = factory patches, loaded into the upper layer.
    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    /** Patch memory. layer: 0 = upper, 1 = lower. Message thread only. */
    /** reference = the internal comparison set (REMOVE BEFORE RELEASE, docs/COMMERCIAL.md). */
    void loadPatch (int slot, int layer, bool reference = false);
    bool isReferenceLoaded (int layer) const;
    juce::String getLoadedName (int layer) const;
    bool writePatch (int slot, int layer, const juce::String& name);
    int getLoadedSlot (int layer) const;
    artinod::presets::PatchBank& getPatchBank() { return patchBank; }

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

    /** Which layer the panel edits; stored with the session, not automatable. */
    juce::Value panelLayer;

    /** Current LFO phase indicators for the panel (0..1 brightness). */
    std::atomic<float> lfoLedUpper { 0.0f }, lfoLedLower { 0.0f };

private:
    artinod::presets::PatchBank patchBank;
    // INTERNAL: ARTINOD_AUDIT_REF=1 exposes the reference set as the program list (audit tool only).
    const bool auditReference = juce::SystemStats::getEnvironmentVariable ("ARTINOD_AUDIT_REF", {}) == "1";

    void handleMidi (const juce::MidiMessage& m);
    void updateParameters();

    artinod::params::LayerParams upperPtrs, lowerPtrs;
    artinod::params::GlobalParams globalPtrs;
    artinod::Synth synth;
    artinod::VoiceParams upperParams, lowerParams;
    artinod::LayerMod upperMod, lowerMod;
    juce::SmoothedValue<float> volume;
    double hostBpm = 120.0;
    bool wasPlaying = false;
    float pitchWheel = 0.0f; // -1..1
    bool sustainPedal = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PolysynthProcessor)
};
