#pragma once

#include "Common.h"

#include <array>
#include <functional>

namespace artinod
{
/**
    Arpeggiator after the owner's manual: it plays the held notes in the order they were
    played (up to 8), over 1 to 4 octaves, in Up, Down, Up & Down or Random order.

    The arpeggiator does not own any voices. It calls noteOn/noteOff callbacks, which the
    synth routes to the layer that the key mode assigns to the arpeggio.
*/
class Arpeggiator
{
public:
    enum class Mode
    {
        Up,
        Down,
        UpDown,
        Random
    };

    static constexpr int kMaxNotes = 8;
    static constexpr float kMinHz = 1.0f;
    static constexpr float kMaxHz = 20.0f;

    std::function<void (int)> onNoteOn;
    std::function<void (int)> onNoteOff;

    void prepare (float sr) noexcept { sampleRate = sr; }

    void reset() noexcept
    {
        stopSounding();
        count = 0;
        step = 0;
        phase = 1.0f;
    }

    void setMode (Mode m) noexcept
    {
        if (m != mode)
        {
            mode = m;
            step = 0;
        }
    }
    void setRange (int octaves) noexcept { range = std::clamp (octaves, 1, 4); }
    void setRateHz (float hz) noexcept { rateHz = std::clamp (hz, 0.1f, 64.0f); }
    void setGate (float fraction) noexcept { gate = std::clamp (fraction, 0.05f, 0.95f); }

    /** Restarts the step clock, e.g. when the host transport starts. */
    void resync (float phaseInStep = 0.0f) noexcept { phase = phaseInStep; }

    void noteOn (int key) noexcept
    {
        for (int i = 0; i < count; ++i)
            if (notes[(size_t) i] == key)
                return;
        if (count == 0)
        {
            step = 0;
            phase = 1.0f; // first note sounds immediately
        }
        if (count < kMaxNotes)
            notes[(size_t) count++] = key;
    }

    void noteOff (int key) noexcept
    {
        for (int i = 0; i < count; ++i)
        {
            if (notes[(size_t) i] == key)
            {
                for (int j = i; j < count - 1; ++j)
                    notes[(size_t) j] = notes[(size_t) j + 1];
                --count;
                break;
            }
        }
        if (count == 0)
            stopSounding();
    }

    void allNotesOff() noexcept
    {
        count = 0;
        stopSounding();
    }

    int heldCount() const noexcept { return count; }

    /** Advance one sample. */
    void tick() noexcept
    {
        if (count == 0)
            return;

        phase += rateHz / sampleRate;
        if (sounding >= 0 && phase >= gate)
            stopSounding();

        if (phase >= 1.0f)
        {
            phase -= std::floor (phase);
            stopSounding();
            sounding = nextNote();
            if (onNoteOn)
                onNoteOn (sounding);
        }
    }

    /** Pattern length for the current notes, mode and range (for tests). */
    int patternLength() const noexcept
    {
        const int n = count * range;
        if (mode == Mode::UpDown)
            return n > 1 ? 2 * n - 2 : n;
        return n;
    }

    /** The note at a given pattern position, Random excluded (for tests). */
    int patternNote (int pos) const noexcept
    {
        const int n = count * range;
        int idx = 0;
        switch (mode)
        {
            case Mode::Up:
            case Mode::Random:
                idx = pos % n;
                break;
            case Mode::Down:
                idx = n - 1 - (pos % n);
                break;
            case Mode::UpDown:
            {
                const int len = patternLength();
                const int p = pos % len;
                idx = p < n ? p : len - p;
                break;
            }
        }
        // Octave-major order: all held notes in played order, then again one octave up, ...
        return notes[(size_t) (idx % count)] + 12 * (idx / count);
    }

private:
    int nextNote() noexcept
    {
        if (mode == Mode::Random)
        {
            const int n = count * range;
            const auto r = (int) (rng.nextU32() % (uint32_t) n);
            return notes[(size_t) (r % count)] + 12 * (r / count);
        }
        const int len = std::max (patternLength(), 1);
        if (step >= len)
            step = 0;
        return patternNote (step++);
    }

    void stopSounding() noexcept
    {
        if (sounding >= 0 && onNoteOff)
            onNoteOff (sounding);
        sounding = -1;
    }

    float sampleRate = 48000.0f;
    float rateHz = 6.0f;
    float gate = 0.5f;
    float phase = 1.0f;
    int range = 1;
    int count = 0;
    int step = 0;
    int sounding = -1;
    Mode mode = Mode::Up;
    std::array<int, kMaxNotes> notes {};
    Random rng { 0xA5A5A5u };
};
} // namespace artinod
