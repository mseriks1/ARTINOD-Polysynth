# ARTINOD Polysynth (working name)

An 8-voice, two-oscillator analogue polysynth plugin, modelled from circuit analysis of a
classic early-1980s polysynth. Own name, own panel design; no third-party trademarks or panel art.

Technical plan (Norwegian): https://claude.ai/artifact/CrHaXHKMzLXWhE9JDmbKVx

## Layout

| Path | What |
|---|---|
| `dsp/include/artinod/` | Framework-independent DSP core (header-only): VCO, HPF, OTA ladder VCF, envelopes, LFO, voice, layer/key assigner |
| `plugin/src/` | JUCE plugin: parameters, processor, (temporary) generic editor |
| `tests/` | Catch2 unit tests for the DSP core |
| `tools/RenderDemo.cpp` | Renders a demo phrase to WAV without a plugin host |
| `docs/open-questions.md` | Values still to verify against hardware data |
| `.github/workflows/build.yml` | CI: tests on Linux, universal macOS AU/VST3/Standalone, auval + pluginval |

JUCE and Catch2 are fetched at configure time and are not stored in the repository.

## Build

DSP tests only (any platform, no JUCE):

    cmake -S . -B build-tests -DPOLY_BUILD_PLUGIN=OFF
    cmake --build build-tests
    ctest --test-dir build-tests

Plugin (macOS):

    cmake -S . -B build -G Xcode -DPOLY_BUILD_TESTS=OFF '-DCMAKE_OSX_ARCHITECTURES=arm64;x86_64'
    cmake --build build --config Release

The macOS plugins are also built on every push to `main`; download the zip from the
workflow run's artifacts and run `INSTALL.command`.

## Status (0.1.0)

Done: one layer of 8 voices, Poly-1/Poly-2/Unison/Solo, hold, portamento, pitch bend,
VCO-1/2 with sync and cross-mod, PWM, source mixer, HPF, 12/24 dB resonant VCF,
two IR3R01-style envelopes with key follow, LFO with delay, VCA with tremolo.

Next: Dual/Split layers, arpeggiator, oversampling, custom panel UI, calibration of the
values listed in `docs/open-questions.md`.
