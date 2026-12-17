#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace artinod;

PolysynthProcessor::PolysynthProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", params::createLayout()),
      upperPtrs (apvts, params::kUpperPrefix),
      lowerPtrs (apvts, params::kLowerPrefix),
      globalPtrs (apvts)
{
    panelLayer = apvts.state.getPropertyAsValue ("panelLayer", nullptr, true);
    if (panelLayer.getValue().isVoid())
        panelLayer = 0;

    // Power-on sounds; a saved session replaces them in setStateInformation.
    loadPatch (0, 0);
    loadPatch (1, 1);
}

bool PolysynthProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
}

void PolysynthProcessor::prepareToPlay (double sampleRate, int)
{
    synth.prepare ((float) sampleRate);
    volume.reset (sampleRate, 0.02);
    volume.setCurrentAndTargetValue (globalPtrs.masterVolume->load());
    updateParameters();
}

void PolysynthProcessor::updateParameters()
{
    const auto& g = globalPtrs;
    auto idx = [] (const std::atomic<float>* a) { return (int) std::lround (a->load()); };

    upperPtrs.fill (upperParams);
    lowerPtrs.fill (lowerParams);
    upperPtrs.applyLfo (synth.getUpper().getLfo());
    lowerPtrs.applyLfo (synth.getLower().getLfo());

    const auto keyMode = static_cast<Synth::KeyMode> (idx (g.keyMode));
    synth.setKeyMode (keyMode);
    synth.setSplitPoint (idx (g.splitPoint));
    synth.setBalance (g.balance->load());

    const auto assign = static_cast<Layer::AssignMode> (idx (g.assignMode));
    synth.getUpper().setAssignMode (assign);
    synth.getLower().setAssignMode (assign);

    // Hold: in Whole and Dual either switch holds everything; in Split each holds its section.
    // The sustain pedal holds the lower section in Split, everything otherwise (manual p. 13).
    const bool hu = g.holdUpper->load() > 0.5f, hl = g.holdLower->load() > 0.5f;
    if (keyMode == Synth::KeyMode::Split)
    {
        synth.getUpper().setHold (hu);
        synth.getLower().setHold (hl || sustainPedal);
    }
    else
    {
        const bool h = hu || hl || sustainPedal;
        synth.getUpper().setHold (h);
        synth.getLower().setHold (h);
    }

    const float drift = g.drift->load() * 2.0f;
    synth.getUpper().setAnalogAmount (drift);
    synth.getLower().setAnalogAmount (drift);

    const int portaMode = idx (g.portaMode);
    // Seconds per octave (constant-rate glide, see Voice::setGlideTime). Range assumed.
    const float glide = expMap (g.portamento->load(), 0.005f, 3.0f);
    synth.getUpper().setGlideTime (portaMode >= 1 ? glide : 0.0f);
    synth.getLower().setGlideTime (portaMode == 2 ? glide : 0.0f);

    synth.setArpEnabled (g.arpOn->load() > 0.5f);
    auto& arp = synth.getArp();
    arp.setMode (static_cast<Arpeggiator::Mode> (idx (g.arpMode)));
    arp.setRange (idx (g.arpRange) + 1);
    static constexpr float stepsPerBeat[] { 0.0f, 1.0f, 2.0f, 3.0f, 4.0f };
    const int sync = std::clamp (idx (g.arpSync), 0, 4);
    if (sync == 0)
        arp.setRateHz (expMap (g.arpRate->load(), Arpeggiator::kMinHz, Arpeggiator::kMaxHz));
    else
        arp.setRateHz ((float) (hostBpm / 60.0) * stepsPerBeat[sync]);

    for (auto* m : { &upperMod, &lowerMod })
    {
        m->bendVco1 = g.bendVco1->load() > 0.5f;
        m->bendVco2 = g.bendVco2->load() > 0.5f;
        m->pitchBendSemis = pitchWheel * g.bendVcoRange->load();
        m->bendVcfOctaves = pitchWheel * g.bendVcf->load() * 4.0f;
    }

    volume.setTargetValue (g.masterVolume->load());
}

void PolysynthProcessor::handleMidi (const juce::MidiMessage& m)
{
    if (m.isNoteOn())
        synth.noteOn (m.getNoteNumber());
    else if (m.isNoteOff())
        synth.noteOff (m.getNoteNumber());
    else if (m.isPitchWheel())
        pitchWheel = (float) (m.getPitchWheelValue() - 8192) / 8192.0f;
    else if (m.isSustainPedalOn())
        sustainPedal = true;
    else if (m.isSustainPedalOff())
        sustainPedal = false;
    else if (m.isAllNotesOff() || m.isAllSoundOff())
        synth.allNotesOff();
}

void PolysynthProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;

    if (auto* ph = getPlayHead())
    {
        if (auto pos = ph->getPosition())
        {
            if (auto bpm = pos->getBpm())
                hostBpm = *bpm;
            const bool playing = pos->getIsPlaying();
            // Align the arpeggio clock to the beat grid when the transport starts.
            if (playing && ! wasPlaying && globalPtrs.arpSync->load() > 0.5f)
            {
                static constexpr double stepsPerBeat[] { 0.0, 1.0, 2.0, 3.0, 4.0 };
                const int sync = std::clamp ((int) std::lround (globalPtrs.arpSync->load()), 0, 4);
                const double ppq = pos->getPpqPosition().orFallback (0.0) * stepsPerBeat[sync];
                synth.getArp().resync ((float) (ppq - std::floor (ppq)));
            }
            wasPlaying = playing;
        }
    }

    updateParameters();

    const int numSamples = buffer.getNumSamples();
    auto* left = buffer.getWritePointer (0);
    int pos = 0;

    auto render = [&] (int until) {
        for (; pos < until; ++pos)
            left[pos] = synth.process (upperParams, lowerParams, upperMod, lowerMod) * volume.getNextValue();
    };

    for (const auto meta : midi)
    {
        render (std::clamp (meta.samplePosition, 0, numSamples));
        handleMidi (meta.getMessage());
        // Pitch bend and pedal changes take effect from this point in the block.
        updateParameters();
    }
    render (numSamples);

    for (int ch = 1; ch < buffer.getNumChannels(); ++ch)
        buffer.copyFrom (ch, 0, buffer, 0, 0, numSamples);

    lfoLedUpper.store (0.5f + 0.5f * synth.getUpper().getLastLfo());
    lfoLedLower.store (0.5f + 0.5f * synth.getLower().getLastLfo());
}

juce::AudioProcessorEditor* PolysynthProcessor::createEditor()
{
    return new PolysynthEditor (*this);
}

static const char* slotProperty (int layer) { return layer == 0 ? "upperPatch" : "lowerPatch"; }
static const char* referenceProperty (int layer) { return layer == 0 ? "upperRef" : "lowerRef"; }

void PolysynthProcessor::loadPatch (int slot, int layer, bool reference)
{
    const auto* prefix = layer == 0 ? params::kUpperPrefix : params::kLowerPrefix;
    if (reference)
        patchBank.loadReference (slot, apvts, prefix);
    else
        patchBank.load (slot, apvts, prefix);
    apvts.state.setProperty (slotProperty (layer), slot, nullptr);
    apvts.state.setProperty (referenceProperty (layer), reference, nullptr);
}

bool PolysynthProcessor::isReferenceLoaded (int layer) const
{
    return (bool) apvts.state.getProperty (referenceProperty (layer), false);
}

juce::String PolysynthProcessor::getLoadedName (int layer) const
{
    const int slot = getLoadedSlot (layer);
    if (slot < 0)
        return "Manual";
    return isReferenceLoaded (layer) ? patchBank.getReferenceName (slot) : patchBank.getName (slot);
}

bool PolysynthProcessor::writePatch (int slot, int layer, const juce::String& name)
{
    if (! patchBank.write (slot, name, apvts, layer == 0 ? params::kUpperPrefix : params::kLowerPrefix))
        return false;
    apvts.state.setProperty (slotProperty (layer), slot, nullptr);
    apvts.state.setProperty (referenceProperty (layer), false, nullptr);
    return true;
}

int PolysynthProcessor::getLoadedSlot (int layer) const
{
    return (int) apvts.state.getProperty (slotProperty (layer), -1);
}

int PolysynthProcessor::getNumPrograms()
{
    return auditReference ? presets::PatchBank::kNumReference : presets::numFactoryPatches();
}

int PolysynthProcessor::getCurrentProgram()
{
    const int slot = getLoadedSlot (0);
    return slot >= 0 && slot < presets::numFactoryPatches() && ! isReferenceLoaded (0) ? slot : 0;
}

void PolysynthProcessor::setCurrentProgram (int index)
{
    if (auditReference && index >= 0 && index < presets::PatchBank::kNumReference)
        loadPatch (index, 0, true);
    else if (index >= 0 && index < presets::numFactoryPatches())
        loadPatch (index, 0);
}

const juce::String PolysynthProcessor::getProgramName (int index)
{
    return juce::String (presets::PatchBank::slotToNumber (index)) + " "
         + (auditReference ? patchBank.getReferenceName (index) : patchBank.getName (index));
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
        {
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
            // replaceState skips a parameter whose stored value equals its current one after
            // rounding, so a switch the host left between steps (0.38) would keep that raw value.
            // Push every parameter to its stored value so the restore is exact.
            for (auto* p : getParameters())
                if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
                    if (auto* v = apvts.getRawParameterValue (rp->getParameterID()))
                        rp->setValueNotifyingHost (rp->convertTo0to1 (v->load()));
            panelLayer.referTo (apvts.state.getPropertyAsValue ("panelLayer", nullptr, true));
        }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new PolysynthProcessor();
}
