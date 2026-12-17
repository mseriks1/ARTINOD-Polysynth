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
