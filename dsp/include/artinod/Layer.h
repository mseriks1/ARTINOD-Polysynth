#pragma once

#include "Lfo.h"
#include "Voice.h"

#include <array>
#include <vector>

namespace artinod
{
/**
    One synth layer: the voices, the shared LFO and the key assigner.

    Assign modes, as described in the owner's manual:
    - Poly1:  one voice per key, first-note priority (a ninth held key is ignored), released
              voices are reused in the order they were originally played, full release.
    - Poly2:  as Poly1, but a new key cuts the release of every earlier note.
    - Unison: all voices are shared out between the held keys (8, 4+4, ...).
    - Solo:   one voice, lowest note priority.
*/
class Layer
{
public:
    static constexpr int kMaxVoices = 8;

    enum class AssignMode
    {
        Poly1,
        Poly2,
        Unison,
        Solo
    };

    /** @param voiceSeedBase distinguishes the voice cards of the two layers. */
    void prepare (float sr, uint32_t voiceSeedBase = 0) noexcept
    {
        sampleRate = sr;
        seedBase = voiceSeedBase;
        lfo.prepare (sr);
        for (auto& v : voices)
            v.prepare (sr);
        applyAnalog();
        heldKeys.reserve (128);
        reset();
    }

    void reset() noexcept
    {
        for (auto& v : voices)
            v.reset();
        voiceKey.fill (-1);
        voiceOrder.fill (0);
        orderCounter = 0;
        heldKeys.clear();
        sustainedKeys.clear();
        lfo.reset();
    }

    void setNumVoices (int n) noexcept
    {
        n = std::clamp (n, 1, kMaxVoices);
        if (n == numVoices)
            return;
        for (int i = n; i < kMaxVoices; ++i)
        {
            voices[(size_t) i].kill();
            voiceKey[(size_t) i] = -1;
        }
        numVoices = n;
        if (mode == AssignMode::Unison || mode == AssignMode::Solo)
            reassignShared();
    }
    int getNumVoices() const noexcept { return numVoices; }

    /** Releases every voice and forgets held keys (key mode changes, all-notes-off). */
    void allNotesOff() noexcept
    {
        heldKeys.clear();
        sustainedKeys.clear();
        for (int i = 0; i < kMaxVoices; ++i)
        {
            if (voiceKey[(size_t) i] >= 0)
                voices[(size_t) i].noteOff();
            voiceKey[(size_t) i] = -1;
        }
    }

    bool isSilent() const noexcept
    {
        for (int i = 0; i < numVoices; ++i)
            if (voices[(size_t) i].isActive())
                return false;
        return true;
    }
    void setAssignMode (AssignMode m) noexcept
    {
        if (m != mode)
        {
            for (auto& v : voices)
                v.noteOff();
            for (auto& a : voiceKey)
                a = -1;
            mode = m;
            if (! heldKeys.empty())
                reassignShared();
        }
    }
    AssignMode getAssignMode() const noexcept { return mode; }

    /** Analogue character: 0 = ideal, 1 = typical unit, 2 = worn. */
    void setAnalogAmount (float a) noexcept
    {
        if (a != analogAmount)
        {
            analogAmount = a;
            applyAnalog();
        }
    }

    void setGlideTime (float seconds) noexcept
    {
        for (auto& v : voices)
            v.setGlideTime (seconds);
    }

    void setHold (bool on) noexcept
    {
        hold = on;
        if (! on)
        {
            for (int key : sustainedKeys)
                if (! isHeld (key))
                    releaseKey (key);
            sustainedKeys.clear();
        }
    }

    Lfo& getLfo() noexcept { return lfo; }
    float getLastLfo() const noexcept { return lastLfo; }

    void noteOn (int key) noexcept
    {
        if (isHeld (key))
            return;
        if (heldKeys.empty() && ! anyGated())
            lfo.retriggerDelay();
        heldKeys.push_back (key);
        removeFrom (sustainedKeys, key);

        switch (mode)
        {
            case AssignMode::Poly1:
            case AssignMode::Poly2:
                assignPoly (key);
                break;
            case AssignMode::Unison:
            case AssignMode::Solo:
                reassignShared();
                break;
        }
    }

    void noteOff (int key) noexcept
    {
        if (! isHeld (key))
            return;
        removeFrom (heldKeys, key);
        if (hold)
        {
            sustainedKeys.push_back (key);
            return;
        }
        releaseKey (key);
    }

    /** Renders one mono sample. */
    float process (const VoiceParams& p, LayerMod m) noexcept
    {
        m.lfo = lfo.process();
        lastLfo = m.lfo;
        float sum = 0.0f;
        for (int i = 0; i < numVoices; ++i)
            sum += voices[(size_t) i].process (p, m);

        // In unison every voice plays all the time, so the level is constant (manual, p. 12).
        const float gain = mode == AssignMode::Unison ? 0.35f : 0.5f;
        return sum * gain;
    }

    /** For tests: note on each voice, -1 if free. */
    int voiceKeyAt (int i) const noexcept { return voiceKey[(size_t) i]; }
    const Voice& voiceAt (int i) const noexcept { return voices[(size_t) i]; }

private:
    bool isHeld (int key) const noexcept
    {
        return std::find (heldKeys.begin(), heldKeys.end(), key) != heldKeys.end();
    }

    static void removeFrom (std::vector<int>& v, int key) noexcept
    {
        v.erase (std::remove (v.begin(), v.end(), key), v.end());
    }

    void applyAnalog() noexcept
    {
        for (int i = 0; i < kMaxVoices; ++i)
            voices[(size_t) i].setAnalog (seedBase + (uint32_t) i + 1u, analogAmount);
    }

    bool anyGated() const noexcept
    {
        for (int i = 0; i < numVoices; ++i)
            if (voiceKey[(size_t) i] >= 0)
                return true;
        return false;
    }

    void releaseKey (int key) noexcept
    {
        if (mode == AssignMode::Unison || mode == AssignMode::Solo)
        {
            reassignShared();
            return;
        }
        for (int i = 0; i < numVoices; ++i)
        {
            if (voiceKey[(size_t) i] == key)
            {
                voices[(size_t) i].noteOff();
                voiceKey[(size_t) i] = -1;
            }
        }
    }

    void assignPoly (int key) noexcept
    {
        // Poly-2: earlier notes lose their release when a new key is played.
        if (mode == AssignMode::Poly2)
            for (int i = 0; i < numVoices; ++i)
                if (voiceKey[(size_t) i] < 0 && voices[(size_t) i].isActive())
                    voices[(size_t) i].kill();

        // Free voice that was assigned longest ago. If none is free, first-note priority:
        // the new key is ignored.
        int best = -1;
        for (int i = 0; i < numVoices; ++i)
        {
            if (voiceKey[(size_t) i] >= 0)
                continue;
            if (best < 0 || voiceOrder[(size_t) i] < voiceOrder[(size_t) best])
                best = i;
        }
        if (best < 0)
            return;

        voiceKey[(size_t) best] = key;
        voiceOrder[(size_t) best] = ++orderCounter;
        voices[(size_t) best].noteOn (key);
    }

    /** Unison and Solo: recompute which keys the voices play from the held/sustained keys. */
    void reassignShared() noexcept
    {
        std::vector<int>& keys = scratch;
        keys = heldKeys;
        for (int k : sustainedKeys)
            keys.push_back (k);

        if (keys.empty())
        {
            for (int i = 0; i < numVoices; ++i)
            {
                if (voiceKey[(size_t) i] >= 0)
                    voices[(size_t) i].noteOff();
                voiceKey[(size_t) i] = -1;
            }
            return;
        }

        if (mode == AssignMode::Solo)
        {
            const int low = *std::min_element (keys.begin(), keys.end());
            for (int i = 1; i < numVoices; ++i)
            {
                if (voiceKey[(size_t) i] >= 0)
                    voices[(size_t) i].noteOff();
                voiceKey[(size_t) i] = -1;
            }
            if (voiceKey[0] != low)
            {
                voiceKey[0] = low;
                voices[0].noteOn (low);
            }
            return;
        }

        // Unison: first-note priority, at most numVoices keys, voices split evenly.
        const int n = std::min<int> ((int) keys.size(), numVoices);
        for (int i = 0; i < numVoices; ++i)
        {
            const int k = keys[(size_t) (i % n)];
            if (voiceKey[(size_t) i] != k)
            {
                voiceKey[(size_t) i] = k;
                voices[(size_t) i].noteOn (k);
            }
        }
    }

    float sampleRate = 48000.0f;
    int numVoices = kMaxVoices;
    AssignMode mode = AssignMode::Poly1;
    bool hold = false;
    float analogAmount = 1.0f;
    uint32_t seedBase = 0;
    float lastLfo = 0.0f;
    std::array<Voice, kMaxVoices> voices;
    std::array<int, kMaxVoices> voiceKey { -1, -1, -1, -1, -1, -1, -1, -1 };
    std::array<uint64_t, kMaxVoices> voiceOrder {};
    uint64_t orderCounter = 0;
    std::vector<int> heldKeys, sustainedKeys, scratch;
    Lfo lfo;
};
} // namespace artinod
