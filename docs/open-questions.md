# Values still to verify

The scanned service manual is 1-bit and partly unreadable. These values are working
assumptions in the code and should be checked against a clearer scan or measurements.

| Value | Where in code | Current value | Source / status |
|---|---|---|---|
| HPF cutoff range | `HighPass6::kMinHz/kMaxHz` | 15 Hz to 2 kHz | Not in manuals. Assumption. |
| VCF lowest cutoff and slider span | `Voice::kVcfBaseHz`, `cutoff * 10` octaves | 15 Hz, 10 octaves | Assumption. |
| VCF ENV mod depth at 10 | `Voice::process` | 4 octaves | Service adj. 13 (1 cycle to 16 cycles). |
| VCF LFO mod depth | `Voice::process` | 1 octave | Service adj. 23 says "50 % modulation". To calibrate. |
| VCO LFO mod depth at 10 | `Voice::process` | +/- 2 octaves | Service adj. 22. |
| VCO ENV mod depth at 10 | `Voice::process` | 4 octaves | Service adj. 8 partly unreadable. |
| Cross-mod depth | `Voice::kCrossModOctaves` | 4 oct per unit | Service adj. 10, partly unreadable. |
| Attack overshoot target | `Envelope::kAttackOvershoot` | 1.3 x peak | Typical RC envelope; to measure. |
| LFO rate range | `Lfo::kMinHz/kMaxHz` | 0.05 to 40 Hz | Spec sheet, OCR uncertain. |
| LFO max delay | `Lfo::kMaxDelaySec` | 4 s | Service adj. 21. |
| VCF feedback source in 12 dB mode | `OtaLadder` | stage 4 | Assumed; check schematic. |
| VCA tremolo depth per step | `Voice::process` | 15 % per step | Assumption. |
| Arpeggio note order | `Arpeggiator` | Order played | Owner's manual p. 13 says notes are played in the order entered. Some units are reported to sort by pitch; verify. |
| Split point | `Synth::setSplitPoint` | C4 (MIDI 60), adjustable | Manual: lower 2 octaves / upper 3 octaves on a 61-key keyboard. |
| Filter input drive | `Voice::kFilterDrive` | 1.6 (makeup 0.55) | Chosen by ear so the OTA tanh is audible; to compare with recordings. |
| Voice tolerances | `VoiceTolerance::make` | VCO +/-2.5 ct, cutoff +/-1 st, env +/-8 %, level +/-0.5 dB | Typical analogue spreads; scaled by the Drift control. |
| VCO drift | `Drift` | +/-4 ct slow, 0.6 ct jitter | Typical; scaled by the Drift control. |

## Patch memory (0.4.0)

| Item | Assumption | Note |
|---|---|---|
| User patch file | `~/Library/Application Support/ARTINOD/J8/UserPatches.xml` | Sandboxed AU hosts (Logic, GarageBand) may redirect or block this path. Check on a Mac before release; fall back to saving user patches in the host session. |
| Host programs | Factory patches only, loaded into Upper | User patches are not exposed as host programs. |

## Circuit engine (0.5.0)

| Item | Assumption | Note |
|---|---|---|
| BA662 and IR3109 OTA cells | Plain differential pairs, no linearising diodes | Sets how hard the mixer, VCF and VCA compress. Datasheets not available. |
| HPF corner at slider 0 | 10 Hz (DC block) | The bias network around TR18A could not be read with certainty. |
| Resonance at full slider | Loop gain 4.6 (self-oscillates) | Depends on TR17A's current range. |
| Source mix law | Linear crossfade of the two OTA currents | TR5A/TR12A drive circuit not fully traced. |
| IR3R01 envelope | Behavioural RC model | Chip internals are not in the manual. |
| MOD-CON scan period | One update per audio block | Not stated in the manual. |
| Portamento range | 5 ms to 3 s per octave | Constant rate is from the schematic; the range is not. |
| Decay/release range | 1 ms to 5 s | Attack max 6 s is from adjustment 20. |

## Roland service bulletins checked (Dec 2026)

- **100204 (1 Aug 1983):** corrects p. 31 of the service notes. BA662A parts are sorted: 15229802 = BA662A VCA; 152298020A = "VF selected" (colour dot); 152298020B = "offset selected" (white dot only). Roland graded the OTAs by forward voltage and offset. This supports modelling per-voice OTA offset and VF spread as a tolerance.
- **100207 (6 Oct 1983):** hum and sound-leakage fix on all four module boards (S/N 333049 and earlier): cut a ground loop near IC28/IC29 and add a 100 Ω resistor. So the early units had some hum and voice bleed. Not modelled (and not wanted).
- Neither is the "Circuit Description, First Edition". It is still missing.
