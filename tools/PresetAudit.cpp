// Hosts the built VST3, plays a short phrase on every factory program and
// reports level, peak and bad samples. Developer tool, not shipped.
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    if (argc < 2)
    {
        std::puts ("usage: polysynth_preset_audit <plugin.vst3> [out-dir]");
        return 2;
    }
    const juce::File pluginFile (juce::File::getCurrentWorkingDirectory().getChildFile (argv[1]));
    const juce::File outDir = argc > 2 ? juce::File::getCurrentWorkingDirectory().getChildFile (argv[2]) : juce::File();

    juce::AudioPluginFormatManager formats;
    formats.addFormat (new juce::VST3PluginFormat());
    juce::OwnedArray<juce::PluginDescription> types;
    juce::VST3PluginFormat vst3;
    vst3.findAllTypesForFile (types, pluginFile.getFullPathName());
    if (types.isEmpty())
    {
        std::puts ("no plugin found");
        return 1;
    }

    constexpr double sr = 48000.0;
    constexpr int block = 256;
    juce::String error;
    auto plugin = formats.createPluginInstance (*types[0], sr, block, error);
    if (plugin == nullptr)
    {
        std::printf ("load failed: %s\n", error.toRawUTF8());
        return 1;
    }
    plugin->setPlayConfigDetails (0, 2, sr, block);
    plugin->prepareToPlay (sr, block);

    int failures = 0;
    std::printf ("%-3s %-20s %8s %8s\n", "#", "name", "rms dB", "peak dB");
    for (int p = 0; p < plugin->getNumPrograms(); ++p)
    {
        plugin->setCurrentProgram (p);
        const auto name = plugin->getProgramName (p);

        const int total = (int) (sr * 4.0);
        juce::AudioBuffer<float> out (2, total);
        juce::AudioBuffer<float> buf (2, block);
        // Chord C3-E3-G3-C4 for 2 s, then low C2 alone for 1 s, then release.
        const int notes[] = { 48, 52, 55, 60 };
        int bad = 0;
        for (int pos = 0; pos < total; pos += block)
        {
            const int n = juce::jmin (block, total - pos);
            juce::MidiBuffer midi;
            auto at = [&] (double sec) { const int s = (int) (sec * sr); return s >= pos && s < pos + n ? s - pos : -1; };
            if (int o = at (0.0); o >= 0) for (int k : notes) midi.addEvent (juce::MidiMessage::noteOn (1, k, (juce::uint8) 100), o);
            if (int o = at (2.0); o >= 0) { for (int k : notes) midi.addEvent (juce::MidiMessage::noteOff (1, k), o); midi.addEvent (juce::MidiMessage::noteOn (1, 36, (juce::uint8) 100), o); }
            if (int o = at (3.0); o >= 0) midi.addEvent (juce::MidiMessage::noteOff (1, 36), o);
            buf.setSize (2, n, false, false, true);
            buf.clear();
            plugin->processBlock (buf, midi);
            for (int c = 0; c < 2; ++c)
            {
                for (int i = 0; i < n; ++i)
                    if (! std::isfinite (buf.getSample (c, i))) ++bad;
                out.copyFrom (c, pos, buf, c, 0, n);
            }
        }
        const float rms = out.getRMSLevel (0, 0, total);
        const float peak = out.getMagnitude (0, total);
        const bool ok = bad == 0 && peak > 0.01f && peak < 1.0f;
        if (! ok) ++failures;
        std::printf ("%-3d %-20s %8.1f %8.1f %s\n", p, name.toRawUTF8(),
                     juce::Decibels::gainToDecibels (rms, -120.0f), juce::Decibels::gainToDecibels (peak, -120.0f),
                     ok ? "" : (bad ? "NaN" : (peak >= 1.0f ? "CLIP" : "SILENT")));

        if (outDir.isDirectory())
        {
            juce::WavAudioFormat wav;
            auto file = outDir.getChildFile (juce::String (p).paddedLeft ('0', 2) + "_" + name.replaceCharacter (' ', '_') + ".wav");
            file.deleteFile();
            if (auto stream = file.createOutputStream())
                if (auto writer = std::unique_ptr<juce::AudioFormatWriter> (wav.createWriterFor (stream.get(), sr, 2, 24, {}, 0)))
                {
                    stream.release();
                    writer->writeFromAudioSampleBuffer (out, 0, total);
                }
        }
    }
    plugin->releaseResources();
    std::printf ("%d of %d programs flagged\n", failures, plugin->getNumPrograms());
    return failures == 0 ? 0 : 1;
}
