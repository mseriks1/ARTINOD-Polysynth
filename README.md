# ARTINOD J8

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

## Status (0.7.0)

Done: two layers (upper/lower) with their own patch, Whole/Dual/Split key modes with
balance and split point, 8 voices (4+4 in Dual/Split), Poly-1/Poly-2/Unison/Solo, hold per
section, polyphonic portamento (off/upper/all), arpeggiator (Up/Down/Up&Down/Random,
1-4 octaves, internal clock or host tempo), pitch bend to VCO-1/VCO-2/VCF,
VCO-1/2 with sync and cross-mod, PWM, source mixer, HPF, 12/24 dB resonant VCF,
two RC-style envelopes with key follow, LFO with delay per layer, VCA with tremolo,
per-voice component tolerances and free-running VCO drift (Drift control), 2x oversampling
with a half-band decimator, filter drive into the OTA saturation, and an ARTINOD panel with the same section layout (see `docs/panel-0.4.0.png`).

Internal (remove before release): a REF button in the patch strip switches Bank/Number to a
read-only set of the original factory patches 11-88 read off the patch sheets, for A/B against
recordings (`docs/reference/`).

Patch memory: 8 banks x 8 patches (11-88). Banks 1-4 are factory patches (16 original
sounds in banks 1-2), banks 5-8 are user patches saved to
`~/Library/Application Support/ARTINOD/J8/UserPatches.xml`. Pick Upper or Lower under
Panel, then Bank and Patch Number to load into that layer. Write, then a bank 5-8 and a
number, stores the edited layer under a name. Host programs list the factory patches.
`tools/PresetAudit.cpp` (`-DPOLY_BUILD_AUDIT=ON`) hosts the built VST3 and checks every
factory program for silence, clipping and NaN.

Circuit engine (0.5.0): the mixer, HPF, IR3109 VCF (four inverting OTA stages, resonance OTA
with bass compensation) and VCA are modelled in volts with the service manual's component
values, and the VCF is tested against ngspice. See `docs/circuits/voice-board.md` and
`spice/`. 0.6.0 adds the control side: 8-bit slider resolution like the module controller's
DAC, constant-rate portamento, the LFO's diode sine, output filter and OTA delay, and the
6 s attack trim (`docs/circuits/control-boards.md`).

Next: calibration of the values listed in
`docs/open-questions.md`, CPU optimisation.
