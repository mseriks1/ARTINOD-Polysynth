#include <artinod/Synth.h>
#include <catch2/catch_test_macros.hpp>

using namespace artinod;

namespace
{
int keysOn (Layer& l)
{
    int n = 0;
    for (int i = 0; i < Layer::kMaxVoices; ++i)
        n += l.voiceKeyAt (i) >= 0 ? 1 : 0;
    return n;
}
} // namespace

TEST_CASE ("Whole mode plays eight voices of the upper patch", "[synth]")
{
    Synth s;
    s.prepare (48000.0f);
    for (int k = 40; k < 50; ++k)
        s.noteOn (k);
    REQUIRE (keysOn (s.getUpper()) == 8);
    REQUIRE (keysOn (s.getLower()) == 0);
}

TEST_CASE ("Dual mode layers both patches with four voices each", "[synth]")
{
    Synth s;
    s.prepare (48000.0f);
    s.setKeyMode (Synth::KeyMode::Dual);
    for (int k = 60; k < 66; ++k)
        s.noteOn (k);
    REQUIRE (keysOn (s.getUpper()) == 4);
    REQUIRE (keysOn (s.getLower()) == 4);
}

TEST_CASE ("Split mode sends keys below the split point to the lower patch", "[synth]")
{
    Synth s;
    s.prepare (48000.0f);
    s.setKeyMode (Synth::KeyMode::Split);
    s.setSplitPoint (60);
    s.noteOn (48);
    s.noteOn (72);
    REQUIRE (s.getLower().voiceKeyAt (0) == 48);
    REQUIRE (s.getUpper().voiceKeyAt (0) == 72);
    REQUIRE (keysOn (s.getLower()) == 1);
    REQUIRE (keysOn (s.getUpper()) == 1);
}

TEST_CASE ("In Split mode the arpeggio plays the lower section only", "[synth]")
{
    Synth s;
    s.prepare (48000.0f);
    s.setKeyMode (Synth::KeyMode::Split);
    s.setArpEnabled (true);
    s.getArp().setRange (4); // transposed notes above the split must stay on the lower patch
    s.noteOn (48);
    s.noteOn (72); // upper section: played directly
    VoiceParams p;
    for (int i = 0; i < 48000; ++i)
        s.process (p, p, {}, {});
    REQUIRE (s.getUpper().voiceKeyAt (0) == 72);
    REQUIRE (keysOn (s.getUpper()) == 1);
    for (int i = 0; i < Layer::kMaxVoices; ++i)
    {
        const int k = s.getLower().voiceKeyAt (i);
        REQUIRE ((k == -1 || (k - 48) % 12 == 0));
    }
}
