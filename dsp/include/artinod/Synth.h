#pragma once

#include "Arpeggiator.h"
#include "Layer.h"

namespace artinod
{
/**
    The whole instrument: two layers (upper and lower), each with its own patch, plus the
    key mode, balance and arpeggiator.

    Key modes, from the owner's manual:
    - Whole: the upper patch plays on all 8 voices over the whole keyboard.
    - Dual:  both patches play on every key, 4 voices each, mixed with Balance.
    - Split: keys below the split point play the lower patch, the rest the upper patch,
             4 voices each.
    The arpeggio plays the upper layer in Whole, both layers in Dual and only the lower
    layer (the keys below the split point) in Split.
*/
class Synth
{
public:
    enum class KeyMode
    {
        Whole,
        Dual,
        Split
    };

    Synth()
    {
        arp.onNoteOn = [this] (int k) { routeOn (k, true); };
        arp.onNoteOff = [this] (int k) { routeOff (k, true); };
    }

    /** Voices run at twice the host rate and are decimated back, to keep sync and
        cross-mod free of aliasing and let the filter saturation stay clean. */
    static constexpr int kOversampling = 2;

    void prepare (float sr) noexcept
    {
        upper.prepare (sr * kOversampling, 0);
        lower.prepare (sr * kOversampling, 8);
        arp.prepare (sr);
        decimator.reset();
        applyVoiceCounts();
    }

    void reset() noexcept
    {
        upper.reset();
        lower.reset();
        arp.reset();
        decimator.reset();
    }

    Layer& getUpper() noexcept { return upper; }
    Layer& getLower() noexcept { return lower; }
    Arpeggiator& getArp() noexcept { return arp; }

    void setKeyMode (KeyMode m) noexcept
    {
        if (m == keyMode)
            return;
        allNotesOff();
        keyMode = m;
        applyVoiceCounts();
    }
    KeyMode getKeyMode() const noexcept { return keyMode; }

    /** First key of the upper section in Split mode (default C4 = 60: two octaves below). */
    void setSplitPoint (int key) noexcept { splitPoint = std::clamp (key, 24, 108); }

    /** -1 = lower only, 0 = equal, +1 = upper only. */
    void setBalance (float b) noexcept { balance = std::clamp (b, -1.0f, 1.0f); }

    void setArpEnabled (bool on) noexcept
    {
        if (on == arpOn)
            return;
        // Hand the held keys over between the arpeggio and direct play.
        allNotesOff();
        arpOn = on;
    }
    bool isArpEnabled() const noexcept { return arpOn; }

    void noteOn (int key) noexcept
    {
        if (arpOn && goesToArp (key))
            arp.noteOn (key);
        else
            routeOn (key, false);
    }

    void noteOff (int key) noexcept
    {
        if (arpOn && goesToArp (key))
            arp.noteOff (key);
        else
            routeOff (key, false);
    }

    void allNotesOff() noexcept
    {
        arp.allNotesOff();
        upper.allNotesOff();
        lower.allNotesOff();
    }

    /** Renders one mono sample. */
    float process (const VoiceParams& up, const VoiceParams& lo, const LayerMod& modUp, const LayerMod& modLo) noexcept
    {
        if (arpOn)
            arp.tick();

        // Equal-power balance between the two layers.
        const float x = 0.25f * kPi * (balance + 1.0f);
        const float gUp = std::sin (x) * 1.414f;
        const float gLo = std::cos (x) * 1.414f;

        float s[kOversampling];
        for (auto& v : s)
        {
            if (keyMode == KeyMode::Whole)
                v = upper.process (up, modUp);
            else
                v = gUp * upper.process (up, modUp) + gLo * lower.process (lo, modLo);
        }
        return decimator.process (s[0], s[1]);
    }

private:
    bool goesToArp (int key) const noexcept { return keyMode != KeyMode::Split || key < splitPoint; }

    void routeOn (int key, bool fromArp) noexcept
    {
        switch (keyMode)
        {
            case KeyMode::Whole:
                upper.noteOn (key);
                break;
            case KeyMode::Dual:
                upper.noteOn (key);
                lower.noteOn (key);
                break;
            case KeyMode::Split:
                if (fromArp || key < splitPoint)
                    lower.noteOn (key);
                else
                    upper.noteOn (key);
                break;
        }
    }

    void routeOff (int key, bool fromArp) noexcept
    {
        switch (keyMode)
        {
            case KeyMode::Whole:
                upper.noteOff (key);
                break;
            case KeyMode::Dual:
                upper.noteOff (key);
                lower.noteOff (key);
                break;
            case KeyMode::Split:
                if (fromArp || key < splitPoint)
                    lower.noteOff (key);
                else
                    upper.noteOff (key);
                break;
        }
    }

    void applyVoiceCounts() noexcept
    {
        const bool whole = keyMode == KeyMode::Whole;
        upper.setNumVoices (whole ? Layer::kMaxVoices : Layer::kMaxVoices / 2);
        lower.setNumVoices (whole ? 1 : Layer::kMaxVoices / 2);
    }

    Layer upper, lower;
    Arpeggiator arp;
    HalfbandDecimator decimator;
    KeyMode keyMode = KeyMode::Whole;
    int splitPoint = 60;
    float balance = 0.0f;
    bool arpOn = false;
};
} // namespace artinod
