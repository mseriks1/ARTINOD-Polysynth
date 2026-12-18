# VCO-kjernen: arbeidsnotat (trinn 1 i ombyggingen)

Kilde: service-manualen, PDF-side 15 (trykt side 12), «MODULE BOARD», VOICE A, skannet i 400 dpi 1-bit.
SPICE: `spice/vco/vco1.cir` og `spice/vco/models.lib`, kjøres med `spice/vco/run.sh <navn> [param=verdi]`.

## Lest sikkert fra skjemaet

| Del | Komponenter | Funksjon |
| --- | --- | --- |
| CV-summering IC1A (4558) | R46A 100k (KCV), R98A 100k (mod), R4A 220k (X-mod/bend), R3 100k (tune), R6A 19k + VR2A 2k ∥ C1A 0,01 µF | Inverterende sum, forsterkning ≈ -0,2, lavpass ≈ 800 Hz |
| Deler til expo | R7A 10k, (R13 390 + R15 TSP102 1k tempco) ∥ R14 3,3k | ≈ 0,089: 1 V/okt KCV gir 17,8 mV/okt på basen (VT·ln2 = 17,8 mV ved 25 °C) |
| Expo IC2 (3046) | Q (pinne 9/10/11) referanse med basen på CV, Q (pinne 6/7/8) utgang med basen på jord, felles emitter | Iut = Iref · 2^KCV |
| Referansestrøm | R9A 470k fra +15 V, servo IC1A-B (4558) med R8A 470k, C4A 1 nF, R11A 4,7k, TR1A (PNP), R12 4,7k | Iref = 15 V / 470k = 31,9 µA |
| Linearitet | R10A 2,2k + VR3A 5k til -15 V, R5A 820k tilbake til summeringen | Litt ekstra CV ved høy strøm, kompenserer HF-tap |
| Integrator IC3A (TL080) | C6A 1000 pF polystyren i serie med R17A 270 Ω, C7A 10 pF kompensasjon, D20A klemme | Stigende sag 0 → 10 V |
| Reset | TR2A 2SK30A-GR over C6A, gate via D1A til komparator, R16A 4,7k gate → drain | JFET leder når komparatoren går høy |
| Komparator IC4A (TL080, uten kompensasjonskondensator) | R18A 1,8k fra sagen, C8A 15 pF positiv tilbakekobling, terskel R19A 3k / R20A 10k fra +13 V, C11A 0,01 µF | Terskel 10,0 V |

Grunnfrekvens: f = Iut / (C6A · 10 V) = 3,19 kHz · 2^KCV (før tune-offset).

## Ikke avklart ennå

1. **Reset-varighet.** Med TIs TL080-makromodell og 2SK30A-GR-modellen gir simuleringen bare delvis reset
   (sagen faller til 5–8 V i stedet for 0 V), uansett strøkapasitans på komparatoren. Den ekte kretsen
   resetter helt, så enten mangler modellene metningsforsinkelsen i TL080 (sannsynlig), eller skannet skjuler
   en kobling. Hørbar betydning: bare tonehøyde på de høyeste tonene (≈ 0,4 % ved 4 kHz hvis reset ≈ 1 µs),
   og det justeres bort med VR3A (LINEARITY) i servicejusteringen.
2. **Trekantomformeren (TR3A, TR4A, IC5).** Slik skjemaet kan leses, virker TR3A/TR4A som en bryter, ikke en
   folding. Hvor sagen kommer inn på IC5 er uklart i skannet. Trenger scope-bilder fra ekte maskin eller et
   bedre skann (ModWiggler-tråden «An in depth look at the Roland Jupiter 8's VCO»).

## Funn fra nett (kilder)

- Encore JP8MK-manualen: en patch er 28 byte, alle kontinuerlige parametre 8-bit (0–255), switcher pakket i
  bitfelt. Bekrefter 8-bits DAC-oppløsningen vi bruker.
- Fabrikklydene finnes som tapedump (polynominal.com, Roland-jupiter8-factory.zip). Gir eksakte verdier.
- Ingen offentlig dump av CPU-ROM-en (Z80) funnet.
- `lucedoriente/Jupiter-8` (KiCad) er en nykonstruksjon med ikke-kommersiell lisens: brukes ikke.

## Implementation in 0.8.0 (dsp/include/artinod/Vco.h)

- **Band-limiting.** A linear-phase BLEP/BLAMP is used: a 16-sample windowed sinc with a Blackman-Harris window, cut off at 0.9 × Nyquist, in a 1024-point-per-sample table. It runs at the voice rate (2 × host rate). This replaces the 2-sample polyBLEP and the naive triangle.
  - Each edge and corner is placed at its exact sub-sample time.
  - Event detection uses the same float sum as the phase update, so no edge is missed or counted twice.
  - Latency is 8 samples at 96 kHz (83 µs).
  - Measured at C7 (2093 Hz at 96 kHz), the worst alias below 20 kHz is: saw under −110 dB, square −75 dB, triangle −109 dB, sine −89 dB. The old version was −57 dB.
- **Triangle polarity.** The converter folds the ramp so its peak falls at the ramp reset.
- **Reset notch.** While TR2A discharges C8A, the ramp sweeps its whole range in about 1 µs (kResetSec), and the triangle follows it down and back up. This is added as a band-limited impulse whose area equals the V notch (½ × depth × 1 µs). The ModWiggler thread and the Doepfer A110 note both show it at the top of the triangle. The sine on VCO-2 inherits it.
  - Open point: the converter op-amps are slew-limited, so the real notch is shallower and wider. Its area, and so its sound, is roughly the same. To be refined against the scope pictures once there is a usable recording.
- **Pulse.** Width is the fraction of the period the output is high. Full PW narrows the low part ("space") to 30 µs at C2, which is 0.39 % of the period (para 11). The old version stopped at 5 %.
- **Modulation depths** (Voice.h): VCO LFO ±1 oct (para 22), VCO ENV 3 oct (para 8), X-MOD 0.6 oct/V of VCO-2's output voltage (para 10).

## SPICE reference corrected (Dec 2026, rebuild stage 0)

The partial reset was caused by the JFET model, not by the schematic. TR2A is an NF510 (≈ 2N4393, R_on ≈ 40 Ω) on the boards the ModWiggler thread measured, not a 2SK30A-GR (R_on ≈ 240 Ω).

With the 2N4393 model and the documented C8A = 15 pF, the netlist resets to 0.6 V in a 0.28 µs pulse. The clone builders who needed C8A = 100–680 pF were using slower op-amps or JFETs. One of them reports that a real comparator works with the documented 15 pF. Run with `run.sh <tag> jfet=J2N4393 kcv=<V>`; `meas.py` summarises the result.

Reference sweep (VR2A = 1k, VR3A = 2.5k, untrimmed):

| KCV (V) | Period (µs) | Saw range (V) |
| --- | --- | --- |
| 0 | 991.8 | 0.59..10.43 |
| 1 | 497.3 | 0.59..10.43 |
| 2 | 248.9 | 0.60..10.43 |
| 3 | 124.3 | 0.62..10.45 |
| 4 | 61.9 | 0.65..10.47 |

This is the reference that the C++ VCO core must match.
