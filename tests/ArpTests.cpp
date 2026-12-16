#include <artinod/Arpeggiator.h>
#include <catch2/catch_test_macros.hpp>

#include <vector>

using namespace artinod;

namespace
{
std::vector<int> pattern (const Arpeggiator& a)
{
    std::vector<int> v;
    for (int i = 0; i < a.patternLength(); ++i)
        v.push_back (a.patternNote (i));
    return v;
}
} // namespace

TEST_CASE ("Arpeggio keeps the order the notes were played", "[arp]")
{
    Arpeggiator a;
    a.setMode (Arpeggiator::Mode::Up);
    a.noteOn (64);
    a.noteOn (60);
    a.noteOn (67);
    REQUIRE (pattern (a) == std::vector<int> { 64, 60, 67 });
}

TEST_CASE ("Arpeggio range transposes one octave per repeat", "[arp]")
{
    Arpeggiator a;
    a.setRange (2);
    a.noteOn (60);
    a.noteOn (64);
    REQUIRE (pattern (a) == std::vector<int> { 60, 64, 72, 76 });

    a.setMode (Arpeggiator::Mode::Down);
    REQUIRE (pattern (a) == std::vector<int> { 76, 72, 64, 60 });

    a.setMode (Arpeggiator::Mode::UpDown);
    REQUIRE (pattern (a) == std::vector<int> { 60, 64, 72, 76, 72, 64 });
}

TEST_CASE ("Arpeggio holds at most eight notes", "[arp]")
{
    Arpeggiator a;
    for (int k = 60; k < 72; ++k)
        a.noteOn (k);
    REQUIRE (a.heldCount() == Arpeggiator::kMaxNotes);
}

TEST_CASE ("Arpeggio clock plays steps at the set rate and releases with the keys", "[arp]")
{
    const float sr = 48000.0f;
    Arpeggiator a;
    a.prepare (sr);
    a.setRateHz (8.0f);
    std::vector<int> played;
    int offs = 0;
    a.onNoteOn = [&] (int k) { played.push_back (k); };
    a.onNoteOff = [&] (int) { ++offs; };

    a.noteOn (60);
    a.noteOn (67);
    for (int i = 0; i < (int) sr; ++i)
        a.tick();
    // 8 steps per second, the first one immediately.
    REQUIRE (played.size() == 8);
    REQUIRE (played[0] == 60);
    REQUIRE (played[1] == 67);

    a.noteOff (60);
    a.noteOff (67);
    REQUIRE (offs == (int) played.size());
}
