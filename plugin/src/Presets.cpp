#include "Presets.h"
#include "Parameters.h"
#include "ReferencePatches.h"

namespace artinod::presets
{
namespace
{
struct FactoryPatch
{
    const char* name;
    std::initializer_list<std::pair<const char*, float>> values; // suffix -> real (denormalised) value
};

// Envelope slider positions for common times (1 ms .. 5 s, exponential):
// 0.27 = 10 ms, 0.40 = 30 ms, 0.54 = 100 ms, 0.62 = 200 ms, 0.73 = 500 ms, 0.81 = 1 s, 0.89 = 2 s, 0.94 = 3 s.
// Cutoff: 0.40 = 240 Hz, 0.50 = 480 Hz, 0.60 = 960 Hz, 0.70 = 1.9 kHz, 0.80 = 3.8 kHz.
// Choices are indices: vco1Wave Tri/Saw/Pulse/Sqr, vco2Wave Sine/Saw/Pulse/Noise, vco1Range 16'/8'/4'/2',
// pwmSource LFO/Man/ENV-1, vcoModDest VCO-1/Both/VCO-2, slope -12/-24, vcfEnvSel ENV-1/ENV-2,
// lfoWave Sine/Ramp/Square/Random.
const FactoryPatch kFactory[] = {
    // ---- Bank 1: pads, brass and strings ----
    { "Warm Poly",
      { { "vco1Wave", 1 }, { "vco2Wave", 1 }, { "vco2Fine", 7 }, { "sourceMix", 0.5f }, { "cutoff", 0.56f },
        { "resonance", 0.12f }, { "vcfEnvMod", 0.28f }, { "vcfKeyFollow", 0.5f }, { "env1A", 0.45f },
        { "env1D", 0.72f }, { "env1S", 0.45f }, { "env1R", 0.72f }, { "env2A", 0.35f }, { "env2D", 0.7f },
        { "env2S", 0.85f }, { "env2R", 0.74f } } },
    { "Brass Section",
      { { "vco1Wave", 1 }, { "vco2Wave", 1 }, { "vco2Fine", 9 }, { "sourceMix", 0.5f }, { "cutoff", 0.42f },
        { "resonance", 0.15f }, { "vcfEnvMod", 0.55f }, { "vcfKeyFollow", 0.6f }, { "env1A", 0.55f },
        { "env1D", 0.66f }, { "env1S", 0.55f }, { "env1R", 0.6f }, { "env2A", 0.42f }, { "env2D", 0.6f },
        { "env2S", 0.9f }, { "env2R", 0.6f }, { "vcoEnvMod", 0.02f }, { "vcoModDest", 1 } } },
    { "Ensemble Strings",
      { { "vco1Wave", 1 }, { "vco2Wave", 2 }, { "vco2Fine", -8 }, { "pwAmount", 0.45f }, { "pwmSource", 0 },
        { "sourceMix", 0.45f }, { "hpf", 0.25f }, { "cutoff", 0.64f }, { "vcfKeyFollow", 0.4f },
        { "lfoRate", 0.42f }, { "env2A", 0.75f }, { "env2D", 0.8f }, { "env2S", 0.9f }, { "env2R", 0.82f },
        { "vcfEnvMod", 0.0f } } },
    { "Glass Pad",
      { { "vco1Wave", 0 }, { "vco2Wave", 0 }, { "vco2Range", 12 }, { "vco2Fine", 4 }, { "sourceMix", 0.4f },
        { "hpf", 0.35f }, { "cutoff", 0.7f }, { "resonance", 0.35f }, { "vcfEnvMod", 0.15f },
        { "vcfLfoMod", 0.12f }, { "lfoRate", 0.3f }, { "env1A", 0.82f }, { "env1D", 0.85f }, { "env1S", 0.5f },
        { "env2A", 0.8f }, { "env2D", 0.8f }, { "env2S", 1.0f }, { "env2R", 0.88f } } },
    { "Poly Sweep",
      { { "vco1Wave", 1 }, { "vco2Wave", 1 }, { "vco2Fine", 12 }, { "sourceMix", 0.5f }, { "cutoff", 0.35f },
        { "resonance", 0.62f }, { "vcfEnvMod", 0.6f }, { "env1A", 0.86f }, { "env1D", 0.9f }, { "env1S", 0.3f },
        { "env1R", 0.85f }, { "env2A", 0.55f }, { "env2S", 1.0f }, { "env2R", 0.85f } } },
    { "Soft Choir",
      { { "vco1Wave", 2 }, { "vco2Wave", 2 }, { "vco2Fine", -6 }, { "pwAmount", 0.55f }, { "pwmSource", 0 },
        { "lfoRate", 0.38f }, { "sourceMix", 0.5f }, { "slope", 0 }, { "cutoff", 0.55f }, { "vcfEnvMod", 0.0f },
        { "vcoLfoMod", 0.015f }, { "lfoDelay", 0.35f }, { "env2A", 0.7f }, { "env2D", 0.8f },
        { "env2S", 0.95f }, { "env2R", 0.8f } } },
    { "Deep Bass",
      { { "vco1Range", 0 }, { "vco1Wave", 3 }, { "vco2Wave", 1 }, { "vco2Range", -12 }, { "vco2Fine", 3 },
        { "sourceMix", 0.45f }, { "cutoff", 0.33f }, { "resonance", 0.25f }, { "vcfEnvMod", 0.45f },
        { "env1A", 0.0f }, { "env1D", 0.6f }, { "env1S", 0.15f }, { "env1R", 0.45f }, { "env2A", 0.0f },
        { "env2D", 0.65f }, { "env2S", 0.75f }, { "env2R", 0.4f } } },
    { "Sync Lead",
      { { "vco1Wave", 1 }, { "vco2Wave", 1 }, { "vco2Sync", 1 }, { "vco2Range", 7 }, { "sourceMix", 0.75f },
        { "vcoEnvMod", 0.35f }, { "vcoModDest", 2 }, { "env1A", 0.0f }, { "env1D", 0.68f }, { "env1S", 0.0f },
        { "cutoff", 0.66f }, { "resonance", 0.2f }, { "vcfEnvMod", 0.2f }, { "vcoLfoMod", 0.02f },
        { "lfoDelay", 0.3f }, { "env2A", 0.1f }, { "env2D", 0.6f }, { "env2S", 0.85f }, { "env2R", 0.5f } } },

    // ---- Bank 2: keys, plucks, bells and effects ----
    { "Pluck Keys",
      { { "vco1Wave", 1 }, { "vco2Wave", 2 }, { "pwAmount", 0.3f }, { "vco2Fine", 5 }, { "sourceMix", 0.4f },
        { "cutoff", 0.38f }, { "resonance", 0.2f }, { "vcfEnvMod", 0.6f }, { "vcfKeyFollow", 0.8f },
        { "env1A", 0.0f }, { "env1D", 0.62f }, { "env1S", 0.0f }, { "env1R", 0.6f }, { "env2A", 0.0f },
        { "env2D", 0.78f }, { "env2S", 0.0f }, { "env2R", 0.66f }, { "env1Kf", 1 }, { "env2Kf", 1 } } },
    { "Tine Keys",
      { { "vco1Wave", 0 }, { "vco2Wave", 0 }, { "vco2Range", 12 }, { "vco2Fine", 2 }, { "sourceMix", 0.3f },
        { "cutoff", 0.62f }, { "vcfEnvMod", 0.25f }, { "env1A", 0.0f }, { "env1D", 0.55f }, { "env1S", 0.0f },
        { "env2A", 0.0f }, { "env2D", 0.86f }, { "env2S", 0.2f }, { "env2R", 0.7f }, { "env2Kf", 1 },
        { "vcaLfoMod", 1 }, { "lfoRate", 0.48f } } },
    { "Cross Mod Bell",
      { { "vco1Wave", 0 }, { "vco2Wave", 0 }, { "vco2Range", 19 }, { "crossMod", 0.35f }, { "sourceMix", 0.15f },
        { "hpf", 0.3f }, { "cutoff", 0.75f }, { "vcfEnvMod", 0.0f }, { "env2A", 0.0f }, { "env2D", 0.9f },
        { "env2S", 0.0f }, { "env2R", 0.88f }, { "env2Kf", 1 } } },
    { "Hollow Square",
      { { "vco1Wave", 3 }, { "vco1Range", 1 }, { "vco2Wave", 2 }, { "pwAmount", 0.2f }, { "vco2Range", 12 },
        { "sourceMix", 0.35f }, { "slope", 0 }, { "cutoff", 0.6f }, { "resonance", 0.3f }, { "vcfEnvMod", 0.2f },
        { "env1D", 0.65f }, { "env1S", 0.4f }, { "env2A", 0.2f }, { "env2D", 0.7f }, { "env2S", 0.8f },
        { "env2R", 0.55f } } },
    { "Wind Sweep",
      { { "vco2Wave", 3 }, { "sourceMix", 1.0f }, { "cutoff", 0.45f }, { "resonance", 0.8f },
        { "vcfLfoMod", 0.35f }, { "lfoRate", 0.12f }, { "lfoWave", 0 }, { "vcfEnvMod", 0.25f },
        { "env1A", 0.9f }, { "env1D", 0.92f }, { "env1S", 0.4f }, { "env2A", 0.85f }, { "env2S", 1.0f },
        { "env2R", 0.92f } } },
    { "Resonant Arp",
      { { "vco1Wave", 1 }, { "vco2Wave", 2 }, { "pwAmount", 0.4f }, { "sourceMix", 0.5f }, { "vco2Fine", 6 },
        { "cutoff", 0.36f }, { "resonance", 0.7f }, { "vcfEnvMod", 0.5f }, { "vcfKeyFollow", 0.7f },
        { "env1A", 0.0f }, { "env1D", 0.5f }, { "env1S", 0.0f }, { "env1R", 0.5f }, { "env2A", 0.0f },
        { "env2D", 0.62f }, { "env2S", 0.25f }, { "env2R", 0.5f } } },
    { "Organ Bars",
      { { "vco1Wave", 3 }, { "vco1Range", 1 }, { "vco2Wave", 0 }, { "vco2Range", 19 }, { "sourceMix", 0.4f },
        { "cutoff", 0.72f }, { "vcfEnvMod", 0.0f }, { "vcaLfoMod", 1 }, { "lfoRate", 0.62f }, { "env2A", 0.1f },
        { "env2D", 0.5f }, { "env2S", 1.0f }, { "env2R", 0.35f } } },
    { "Velvet Strings",
      { { "vco1Wave", 1 }, { "vco2Wave", 1 }, { "vco2Fine", -11 }, { "sourceMix", 0.5f }, { "slope", 0 },
        { "hpf", 0.2f }, { "cutoff", 0.58f }, { "vcfEnvMod", 0.1f }, { "vcoLfoMod", 0.012f },
        { "lfoRate", 0.47f }, { "lfoDelay", 0.4f }, { "env1A", 0.8f }, { "env2A", 0.8f }, { "env2D", 0.8f },
        { "env2S", 0.95f }, { "env2R", 0.86f } } },
};

/**
    INTERNAL REFERENCE ONLY - REMOVE BEFORE RELEASE (docs/COMMERCIAL.md).
    Panel settings read off a screenshot of another vendor's emulation, so we can A/B the same
    patch. Slider positions are read by eye (0..1); time laws differ between products.
    Stored in bank 4: 41 = REF Reso Pad, 42 = REF Default.
*/
constexpr int kReferenceSlot = 24;
const FactoryPatch kReferenceInit {
    "REF Default",
    { { "vco1Range", 1 }, { "vco1Wave", 1 }, { "crossMod", 0.0f }, { "vco2Range", 0 }, { "vco2Fine", 5 },
      { "vco2Wave", 1 }, { "vco2Sync", 0 }, { "vco2Low", 0 }, { "vcoLfoMod", 0.0f }, { "vcoEnvMod", 0.0f },
      { "vcoModDest", 0 }, { "pwAmount", 0.46f }, { "pwmSource", 1 }, { "sourceMix", 0.5f }, { "hpf", 0.0f },
      { "cutoff", 1.0f }, { "resonance", 0.0f }, { "slope", 1 }, { "vcfEnvMod", 1.0f }, { "vcfEnvSel", 0 },
      { "vcfLfoMod", 0.0f }, { "vcfKeyFollow", 1.0f }, { "vcaLevel", 1.0f }, { "vcaLfoMod", 0 },
      { "env1A", 0.0f }, { "env1D", 0.39f }, { "env1S", 0.39f }, { "env1R", 0.14f }, { "env1Kf", 0 }, { "env1Inv", 0 },
      { "env2A", 0.0f }, { "env2D", 0.39f }, { "env2S", 0.93f }, { "env2R", 0.14f }, { "env2Kf", 0 },
      { "lfoWave", 0 }, { "lfoRate", 0.0f }, { "lfoDelay", 0.46f } }
};
const FactoryPatch kReference {
    "REF Reso Pad",
    { { "vco1Range", 1 }, { "vco1Wave", 1 }, { "crossMod", 0.0f }, { "vco2Range", 0 }, { "vco2Fine", 10 },
      { "vco2Wave", 1 }, { "vco2Sync", 0 }, { "vco2Low", 0 }, { "vcoLfoMod", 0.0f }, { "vcoEnvMod", 0.0f },
      { "vcoModDest", 1 }, { "pwAmount", 0.72f }, { "pwmSource", 1 }, { "sourceMix", 0.55f }, { "hpf", 0.18f },
      { "cutoff", 0.49f }, { "resonance", 0.81f }, { "slope", 1 }, { "vcfEnvMod", 0.96f }, { "vcfEnvSel", 0 },
      { "vcfLfoMod", 0.0f }, { "vcfKeyFollow", 0.8f }, { "vcaLevel", 0.96f }, { "vcaLfoMod", 0 },
      { "env1A", 0.0f }, { "env1D", 0.82f }, { "env1S", 0.0f }, { "env1R", 0.75f }, { "env1Kf", 0 }, { "env1Inv", 0 },
      { "env2A", 0.66f }, { "env2D", 0.37f }, { "env2S", 0.91f }, { "env2R", 0.49f }, { "env2Kf", 0 },
      { "lfoWave", 0 }, { "lfoRate", 0.68f }, { "lfoDelay", 0.0f } }
};
} // namespace

int numFactoryPatches() { return (int) std::size (kFactory); }

PatchBank::PatchBank()
{
    for (int i = 0; i < kNumSlots; ++i)
    {
        juce::ValueTree t ("PATCH");
        t.setProperty ("name", "Init", nullptr);
        if (i < numFactoryPatches())
        {
            t.setProperty ("name", kFactory[i].name, nullptr);
            for (const auto& [suffix, value] : kFactory[i].values)
                t.setProperty (suffix, value, nullptr);
        }
        if (i == kReferenceSlot)
        {
            t.setProperty ("name", kReference.name, nullptr);
            for (const auto& [suffix, value] : kReference.values)
                t.setProperty (suffix, value, nullptr);
        }
        if (i == kReferenceSlot + 1)
        {
            t.setProperty ("name", kReferenceInit.name, nullptr);
            for (const auto& [suffix, value] : kReferenceInit.values)
                t.setProperty (suffix, value, nullptr);
        }
        slots[(size_t) i] = t;
    }
    loadUserBanks();

    // INTERNAL REFERENCE ONLY - REMOVE BEFORE RELEASE (docs/COMMERCIAL.md).
    static_assert (std::size (reference::kPatches) == kNumReference);
    for (int i = 0; i < kNumReference; ++i)
    {
        const auto& r = reference::kPatches[i];
        jassert (r.number == slotToNumber (i));
        juce::ValueTree t ("PATCH");
        t.setProperty ("name", r.name, nullptr);
        for (const auto& v : r.values)
            t.setProperty (v.suffix, v.value, nullptr);
        referenceSlots[(size_t) i] = t;
    }
}

juce::String PatchBank::getReferenceName (int slot) const
{
    return referenceSlots[(size_t) juce::jlimit (0, kNumReference - 1, slot)].getProperty ("name").toString();
}

void PatchBank::loadReference (int slot, juce::AudioProcessorValueTreeState& state, const juce::String& prefix) const
{
    loadTree (referenceSlots[(size_t) juce::jlimit (0, kNumReference - 1, slot)], state, prefix);
}

juce::String PatchBank::getName (int slot) const
{
    return slots[(size_t) juce::jlimit (0, kNumSlots - 1, slot)].getProperty ("name").toString();
}

void PatchBank::load (int slot, juce::AudioProcessorValueTreeState& state, const juce::String& prefix) const
{
    loadTree (slots[(size_t) juce::jlimit (0, kNumSlots - 1, slot)], state, prefix);
}

void PatchBank::loadTree (const juce::ValueTree& t, juce::AudioProcessorValueTreeState& state,
                          const juce::String& prefix)
{
    for (const auto& suffix : params::layerParamSuffixes())
    {
        if (auto* p = state.getParameter (prefix + suffix))
        {
            const float normalised = t.hasProperty (suffix) ? p->convertTo0to1 ((float) t.getProperty (suffix))
                                                            : p->getDefaultValue();
            p->beginChangeGesture();
            p->setValueNotifyingHost (normalised);
            p->endChangeGesture();
        }
    }
}

juce::ValueTree PatchBank::capture (const juce::String& name, juce::AudioProcessorValueTreeState& state,
                                    const juce::String& prefix)
{
    juce::ValueTree t ("PATCH");
    t.setProperty ("name", name, nullptr);
    for (const auto& suffix : params::layerParamSuffixes())
        if (auto* p = state.getParameter (prefix + suffix))
            t.setProperty (suffix, p->convertFrom0to1 (p->getValue()), nullptr);
    return t;
}

bool PatchBank::write (int slot, const juce::String& name, juce::AudioProcessorValueTreeState& state,
                       const juce::String& prefix)
{
    if (! isUserSlot (slot) || slot >= kNumSlots)
        return false;
    slots[(size_t) slot] = capture (name.substring (0, 24), state, prefix);
    saveUserBanks();
    return true;
}

juce::File PatchBank::userBankFile()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
        .getChildFile ("ARTINOD")
        .getChildFile ("J8")
        .getChildFile ("UserPatches.xml");
}

void PatchBank::loadUserBanks()
{
    const auto file = userBankFile();
    if (! file.existsAsFile())
        return;
    if (auto xml = juce::XmlDocument::parse (file))
    {
        const auto root = juce::ValueTree::fromXml (*xml);
        for (const auto& child : root)
        {
            const int slot = (int) child.getProperty ("slot", -1);
            if (isUserSlot (slot) && slot < kNumSlots)
                slots[(size_t) slot] = child.createCopy();
        }
    }
}

void PatchBank::saveUserBanks() const
{
    juce::ValueTree root ("ARTINOD_J8_USER_PATCHES");
    root.setProperty ("version", 1, nullptr);
    for (int i = kFirstUserSlot; i < kNumSlots; ++i)
    {
        auto c = slots[(size_t) i].createCopy();
        c.setProperty ("slot", i, nullptr);
        root.appendChild (c, nullptr);
    }
    const auto file = userBankFile();
    file.getParentDirectory().createDirectory();
    if (auto xml = root.createXml())
        xml->writeTo (file);
}
} // namespace artinod::presets
