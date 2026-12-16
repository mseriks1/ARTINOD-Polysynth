#include <artinod/Envelope.h>
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

using namespace artinod;

TEST_CASE ("Envelope attack reaches the peak at the set time", "[env]")
{
    const float sr = 48000.0f;
    Envelope e;
    e.prepare (sr);
    Envelope::Params p;
    p.attackSec = 0.1f;
    p.sustain = 0.5f;
    e.setParams (p);
    e.gateOn (60.0f);

    int samples = 0;
    while (e.getStage() == Envelope::Stage::Attack && samples < 48000)
    {
        e.process();
        ++samples;
    }
    REQUIRE (samples / sr == Catch::Approx (0.1).margin (0.002));
}

TEST_CASE ("Envelope decays to sustain and releases to idle", "[env]")
{
    const float sr = 48000.0f;
    Envelope e;
    e.prepare (sr);
    Envelope::Params p;
    p.attackSec = 0.001f;
    p.decaySec = 0.05f;
    p.sustain = 0.4f;
    p.releaseSec = 0.05f;
    e.setParams (p);
    e.gateOn (60.0f);
    for (int i = 0; i < 9600; ++i)
        e.process();
    REQUIRE (e.getValue() == Catch::Approx (0.4f).margin (0.01f));

    e.gateOff();
    for (int i = 0; i < 9600 && e.isActive(); ++i)
        e.process();
    REQUIRE_FALSE (e.isActive());
}

TEST_CASE ("Key follow shortens segments for higher notes", "[env]")
{
    const float sr = 48000.0f;
    auto attackSamples = [sr] (float note) {
        Envelope e;
        e.prepare (sr);
        Envelope::Params p;
        p.attackSec = 0.2f;
        p.keyFollow = 1.0f;
        e.setParams (p);
        e.gateOn (note);
        int n = 0;
        while (e.getStage() == Envelope::Stage::Attack)
        {
            e.process();
            ++n;
        }
        return n;
    };
    REQUIRE (attackSamples (84.0f) < attackSamples (60.0f));
    REQUIRE (attackSamples (60.0f) < attackSamples (36.0f));
}
