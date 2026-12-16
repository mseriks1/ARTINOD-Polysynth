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

private:
    void loadUserBanks();
    void saveUserBanks() const;

    std::array<juce::ValueTree, kNumSlots> slots;
};

/** Number of factory patches (the host's program list). */
int numFactoryPatches();
} // namespace artinod::presets
