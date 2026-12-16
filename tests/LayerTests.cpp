#include <artinod/Layer.h>
#include <catch2/catch_test_macros.hpp>

using namespace artinod;

namespace
{
int countKey (const Layer& l, int key)
{
    int n = 0;
    for (int i = 0; i < Layer::kMaxVoices; ++i)
        n += l.voiceKeyAt (i) == key ? 1 : 0;
    return n;
}

void run (Layer& l, const VoiceParams& p, int samples)
{
    for (int i = 0; i < samples; ++i)
        l.process (p, {});
}
} // namespace

TEST_CASE ("Poly-1: first-note priority, a ninth key is ignored", "[assign]")
{
    Layer l;
    l.prepare (48000.0f);
    for (int k = 60; k < 68; ++k)
        l.noteOn (k);
    l.noteOn (70);
    REQUIRE (countKey (l, 70) == 0);
    for (int k = 60; k < 68; ++k)
        REQUIRE (countKey (l, k) == 1);
}

TEST_CASE ("Poly-1: released voices are reused in the order first played", "[assign]")
{
    Layer l;
    l.prepare (48000.0f);
    for (int k = 60; k < 68; ++k)
        l.noteOn (k);
    for (int k = 60; k < 68; ++k)
        l.noteOff (k);

    l.noteOn (72); // must take the voice that played 60, the oldest
    REQUIRE (l.voiceKeyAt (0) == 72);
    l.noteOn (73);
    REQUIRE (l.voiceKeyAt (1) == 73);
}

TEST_CASE ("Poly-2: a new key cuts the release of earlier notes", "[assign]")
{
    VoiceParams p;
    p.env2.releaseSec = 3.0f;
    Layer l;
    l.prepare (48000.0f);
    l.setAssignMode (Layer::AssignMode::Poly2);
    l.noteOn (60);
    run (l, p, 480);
    l.noteOff (60);
    run (l, p, 480);
    REQUIRE (l.voiceAt (0).isActive());

    l.noteOn (64);
    REQUIRE_FALSE (l.voiceAt (0).isActive());
}

TEST_CASE ("Unison shares all voices between held keys", "[assign]")
{
    Layer l;
    l.prepare (48000.0f);
    l.setAssignMode (Layer::AssignMode::Unison);
    l.noteOn (60);
    REQUIRE (countKey (l, 60) == 8);
    l.noteOn (67);
    REQUIRE (countKey (l, 60) == 4);
    REQUIRE (countKey (l, 67) == 4);
    l.noteOff (60);
    REQUIRE (countKey (l, 67) == 8);
}

TEST_CASE ("Solo plays one voice with lowest-note priority", "[assign]")
{
    Layer l;
    l.prepare (48000.0f);
    l.setAssignMode (Layer::AssignMode::Solo);
    l.noteOn (64);
    l.noteOn (60);
    REQUIRE (l.voiceKeyAt (0) == 60);
    l.noteOn (67);
    REQUIRE (l.voiceKeyAt (0) == 60);
    l.noteOff (60);
    REQUIRE (l.voiceKeyAt (0) == 64);
    for (int i = 1; i < Layer::kMaxVoices; ++i)
        REQUIRE (l.voiceKeyAt (i) == -1);
}

TEST_CASE ("Hold keeps released notes sounding until hold is switched off", "[assign]")
{
    VoiceParams p;
    Layer l;
    l.prepare (48000.0f);
    l.setHold (true);
    l.noteOn (60);
    l.noteOff (60);
    REQUIRE (countKey (l, 60) == 1);
    l.setHold (false);
    REQUIRE (countKey (l, 60) == 0);
}

TEST_CASE ("A layer renders finite, non-silent audio", "[layer]")
{
    VoiceParams p;
    p.cutoff = 0.7f;
    p.resonance = 0.5f;
    Layer l;
    l.prepare (48000.0f);
    l.noteOn (48);
    l.noteOn (55);
    l.noteOn (64);
    double energy = 0.0;
    for (int i = 0; i < 48000; ++i)
    {
        const float s = l.process (p, {});
        REQUIRE (std::isfinite (s));
        energy += (double) s * s;
    }
    REQUIRE (energy > 1.0);
}
