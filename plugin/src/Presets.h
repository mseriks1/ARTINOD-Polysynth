#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace artinod::presets
{
/**
    Patch memory laid out like the instrument it models: 8 banks of 8 patches, addressed
    as two digits (11 .. 88). Banks 1-4 hold factory patches and are read-only; banks 5-8
    are the user's own and are saved to a file on disk.

    A patch is one layer's sound (the parameters with the u_/l_ prefix stripped), so any
    patch can be loaded into the upper or the lower layer.
*/
class PatchBank
{
public:
    static constexpr int kBanks = 8;
    static constexpr int kPatchesPerBank = 8;
    static constexpr int kNumSlots = kBanks * kPatchesPerBank;
    static constexpr int kFirstUserSlot = 4 * kPatchesPerBank;

    PatchBank();

    /** Slot 0..63 to the panel number 11..88. */
    static int slotToNumber (int slot) { return (slot / kPatchesPerBank + 1) * 10 + slot % kPatchesPerBank + 1; }
    static bool isUserSlot (int slot) { return slot >= kFirstUserSlot; }

    juce::String getName (int slot) const;

    /** Copies the stored patch into the layer with this parameter prefix. */
    void load (int slot, juce::AudioProcessorValueTreeState& state, const juce::String& prefix) const;

    /** Stores the layer's current sound into a user slot and saves the user banks. */
    bool write (int slot, const juce::String& name, juce::AudioProcessorValueTreeState& state,
                const juce::String& prefix);

    /** Where the user banks live: ~/Library/Application Support/ARTINOD/J8 on macOS. */
    static juce::File userBankFile();

    /** Captures a layer as a patch tree (also used for tests and the audit tool). */
    static juce::ValueTree capture (const juce::String& name, juce::AudioProcessorValueTreeState& state,
                                    const juce::String& prefix);

    /**
        INTERNAL REFERENCE ONLY - REMOVE BEFORE RELEASE (docs/COMMERCIAL.md).
        A read-only set of 64 comparison patches read off the original instrument's factory patch
        sheets, addressed with the same bank/number pairs (11 .. 88). Used to A/B our circuit model
        against recordings of the original playing the same patch number.
    */
    static constexpr int kNumReference = 64;
    juce::String getReferenceName (int slot) const;
    void loadReference (int slot, juce::AudioProcessorValueTreeState& state, const juce::String& prefix) const;

private:
    void loadUserBanks();
    void saveUserBanks() const;

    static void loadTree (const juce::ValueTree& t, juce::AudioProcessorValueTreeState& state,
                          const juce::String& prefix);

    std::array<juce::ValueTree, kNumSlots> slots;
    std::array<juce::ValueTree, kNumReference> referenceSlots;
};

/** Number of factory patches (the host's program list). */
int numFactoryPatches();
} // namespace artinod::presets
