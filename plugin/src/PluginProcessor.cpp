#include "PluginProcessor.h"

PolysynthProcessor::PolysynthProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", artinod::params::createLayout()),
      ptrs (apvts)
{
}

bool PolysynthProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
}

void PolysynthProcessor::prepareToPlay (double sampleRate, int)
{
    layer.prepare ((float) sampleRate);
    volume.reset (sampleRate, 0.02);
    volume.setCurrentAndTargetValue (ptrs.masterVolume->load());
    updateBlockParameters();
}

void PolysynthProcessor::updateBlockParameters()
{
    ptrs.fill (voiceParams);

    layer.setAssignMode (static_cast<artinod::Layer::AssignMode> ((int) std::lround (ptrs.assignMode->load())));
    layer.setHold (ptrs.hold->load() > 0.5f || sustainPedal);
    layer.setDetuneAmount (ptrs.drift->load() * 2.0f);

    const float porta = ptrs.portamento->load();
    layer.setGlideTime (porta <= 0.0f ? 0.0f : artinod::expMap (porta, 0.005f, 3.0f));

    auto& lfo = layer.getLfo();
    lfo.setWave (static_cast<artinod::Lfo::Wave> ((int) std::lround (ptrs.lfoWave->load())));
    lfo.setRate (artinod::expMap (ptrs.lfoRate->load(), artinod::Lfo::kMinHz, artinod::Lfo::kMaxHz));
    lfo.setDelay (ptrs.lfoDelay->load() * artinod::Lfo::kMaxDelaySec);

    layerMod.bendVco1 = ptrs.bendVco1->load() > 0.5f;
    layerMod.bendVco2 = ptrs.bendVco2->load() > 0.5f;
    layerMod.pitchBendSemis = pitchWheel * ptrs.bendVcoRange->load();
    layerMod.bendVcfOctaves = pitchWheel * ptrs.bendVcf->load() * 4.0f;

    volume.setTargetValue (ptrs.masterVolume->load());
}

void PolysynthProcessor::handleMidi (const juce::MidiMessage& m)
{
    if (m.isNoteOn())
        layer.noteOn (m.getNoteNumber());
    else if (m.isNoteOff())
        layer.noteOff (m.getNoteNumber());
    else if (m.isPitchWheel())
        pitchWheel = (float) (m.getPitchWheelValue() - 8192) / 8192.0f;
    else if (m.isSustainPedalOn())
        sustainPedal = true;
    else if (m.isSustainPedalOff())
        sustainPedal = false;
    else if (m.isAllNotesOff() || m.isAllSoundOff())
        layer.reset();
}

void PolysynthProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    updateBlockParameters();

    const int numSamples = buffer.getNumSamples();
    auto* left = buffer.getWritePointer (0);
    int pos = 0;

    for (const auto meta : midi)
    {
        const int at = std::clamp (meta.samplePosition, 0, numSamples);
        for (; pos < at; ++pos)
            left[pos] = layer.process (voiceParams, layerMod) * volume.getNextValue();
        handleMidi (meta.getMessage());
        // Pitch bend and pedal changes take effect from this point in the block.
        updateBlockParameters();
    }
    for (; pos < numSamples; ++pos)
        left[pos] = layer.process (voiceParams, layerMod) * volume.getNextValue();

    for (int ch = 1; ch < buffer.getNumChannels(); ++ch)
        buffer.copyFrom (ch, 0, buffer, 0, 0, numSamples);
}

juce::AudioProcessorEditor* PolysynthProcessor::createEditor()
{
    // Temporary: the host-style generic editor until the custom panel is designed.
    return new juce::GenericAudioProcessorEditor (*this);
}

void PolysynthProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void PolysynthProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new PolysynthProcessor();
}
