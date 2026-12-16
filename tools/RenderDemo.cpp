// Renders a short demo phrase through the DSP core to a 24-bit WAV file, without any plugin host.
// Usage: polysynth_render_demo out.wav

#include <artinod/Synth.h>

#include <chrono>

#include <cstdio>
#include <fstream>
#include <vector>

using namespace artinod;

namespace
{
void writeWav (const char* path, const std::vector<float>& x, int sr)
{
    std::ofstream f (path, std::ios::binary);
    auto u32 = [&f] (uint32_t v) { f.write (reinterpret_cast<const char*> (&v), 4); };
    auto u16 = [&f] (uint16_t v) { f.write (reinterpret_cast<const char*> (&v), 2); };
    const uint32_t dataBytes = (uint32_t) x.size() * 3u;
    f.write ("RIFF", 4);
    u32 (36u + dataBytes);
    f.write ("WAVEfmt ", 8);
    u32 (16);
    u16 (1);
    u16 (1);
    u32 ((uint32_t) sr);
    u32 ((uint32_t) sr * 3u);
    u16 (3);
    u16 (24);
    f.write ("data", 4);
    u32 (dataBytes);
    for (float s : x)
    {
        const auto v = (int32_t) std::lround (std::clamp (s, -1.0f, 1.0f) * 8388607.0f);
        const char b[3] { (char) (v & 0xff), (char) ((v >> 8) & 0xff), (char) ((v >> 16) & 0xff) };
        f.write (b, 3);
    }
}

struct Event
{
    double time;
    int key;
    bool on;
};
} // namespace

int main (int argc, char** argv)
{
    if (argc < 2)
    {
        std::fprintf (stderr, "usage: %s out.wav\n", argv[0]);
        return 1;
    }
    const int sr = 48000;
    Synth synth;
    synth.prepare ((float) sr);
    synth.getUpper().getLfo().setRate (5.5f);
    auto& layer = synth.getUpper();
    double renderSeconds = 0.0;

    std::vector<float> out;
    auto renderSection = [&] (VoiceParams p, const std::vector<Event>& events, double length, float sweepFrom, float sweepTo) {
        size_t next = 0;
        const int n = (int) (length * sr);
        for (int i = 0; i < n; ++i)
        {
            const double t = (double) i / sr;
            while (next < events.size() && events[next].time <= t)
            {
                if (events[next].on)
                    synth.noteOn (events[next].key);
                else
                    synth.noteOff (events[next].key);
                ++next;
            }
            p.cutoff = sweepFrom + (sweepTo - sweepFrom) * (float) (t / length);
            const auto t0 = std::chrono::steady_clock::now();
            const float y = synth.process (p, p, {}, {});
            renderSeconds += std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
            out.push_back (0.8f * y);
        }
    };

    // 1. Brass-like pad: two detuned saws, envelope on the filter.
    {
        VoiceParams p;
        p.sourceMix = 0.5f;
        p.vco2Fine = 0.07f;
        p.resonance = 0.25f;
        p.vcfEnvMod = 0.45f;
        p.env1 = { 0.08f, 0.6f, 0.35f, 0.5f, 0.0f };
        p.env2 = { 0.03f, 0.5f, 0.85f, 0.6f, 0.0f };
        renderSection (p,
                       { { 0.0, 48, true }, { 0.0, 55, true }, { 0.0, 60, true }, { 0.0, 64, true },
                         { 1.6, 48, false }, { 1.6, 55, false }, { 1.6, 60, false }, { 1.6, 64, false },
                         { 2.0, 45, true }, { 2.0, 52, true }, { 2.0, 57, true }, { 2.0, 60, true },
                         { 3.6, 45, false }, { 3.6, 52, false }, { 3.6, 57, false }, { 3.6, 60, false } },
                       4.6, 0.55f, 0.6f);
    }
    // 2. Resonant 24 dB sweep on a pulse wave with PWM from the LFO.
    {
        VoiceParams p;
        p.vco1Wave = Vco::Wave::Pulse;
        p.pwAmount = 0.6f;
        p.pwmSource = 0;
        p.resonance = 0.8f;
        p.env2 = { 0.005f, 0.3f, 0.9f, 0.3f, 0.0f };
        renderSection (p, { { 0.0, 36, true }, { 0.0, 43, true }, { 3.2, 36, false }, { 3.2, 43, false } }, 3.8, 0.35f, 0.85f);
    }
    // 3. Cross-mod and sync lead.
    {
        VoiceParams p;
        p.vco2Sync = true;
        p.vco2Semis = 7.0f;
        p.crossMod = 0.25f;
        p.sourceMix = 0.7f;
        p.resonance = 0.3f;
        p.vcfEnvMod = 0.3f;
        p.env1 = { 0.001f, 0.25f, 0.2f, 0.2f, 0.0f };
        p.env2 = { 0.002f, 0.2f, 0.7f, 0.25f, 0.0f };
        layer.setAssignMode (Layer::AssignMode::Solo);
        std::vector<Event> ev;
        const int melody[] { 60, 63, 67, 70, 72, 70, 67, 63 };
        for (int i = 0; i < 8; ++i)
        {
            ev.push_back ({ i * 0.3, melody[i], true });
            ev.push_back ({ i * 0.3 + 0.25, melody[i], false });
        }
        renderSection (p, ev, 3.0, 0.62f, 0.62f);
    }

    float peak = 0.0f;
    for (float s : out)
        peak = std::max (peak, std::abs (s));
    if (peak > 0.0f)
        for (float& s : out)
            s *= 0.89f / peak; // normalise to about -1 dBFS

    writeWav (argv[1], out, sr);
    const double audioSeconds = (double) out.size() / sr;
    std::printf ("wrote %s: %.1f s, peak before normalising %.3f, render %.1f %% of real time\n", argv[1],
                 audioSeconds, (double) peak, 100.0 * renderSeconds / audioSeconds);
    return 0;
}
