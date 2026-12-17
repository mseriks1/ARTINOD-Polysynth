# Kalibreringsmål fra service-manualen (ADJUSTMENTS, para. 1–26)

Dette er målinger Roland stiller hver ekte JP-8 inn etter, med panelinnstillingene vist i hvert avsnitt.
Hver linje blir en automatisk test emuleringen må bestå. Kilde: service-manualen, PDF-side 30–37
(trykte sider 24–31). «(S/N ··0600–)» betyr senere serienummer; verdien står i parentes i manualen.
Oppvarming: minst 30 minutter før justering. Referansetone A = 442 Hz.

| Para | Hva | Innstilling | Mål |
| --- | --- | --- | --- |
| 1 | Forsyning | DVM på kraftkortet | -15 V ±10 mV, +15 V ±500 mV, +5 V ±400 mV |
| 2 | VCO-forsyning | MOD IC1 pinne 4 | -13 V ±5 mV (CON VR4), IC1 pinne 8 +13 V ±200 mV |
| 3 | Panelpotmetre | INT TP-3, alle panelpotter fullt opp | +5 V ±2 mV (Panel A VR1). ADC-område 0–5 V |
| 4 | Tangent-DAC | KCV OUT, C0 → C5 | 0,000 V ved C0, 5,000 V ved C5, **1 V/okt ±2 mV** |
| 5 | VCO MOD BAL | MOD TP-3 | 0,000 V |
| 6 | VCO-stemming (testmodus, uten autotune) | SOURCE MIX helt til VCO-1 eller VCO-2 | **A3 = 884 Hz, A1 = 221 Hz; RANGE 2': A3 = 3536 Hz** (T, W og L justeres til alle tre stemmer) |
| 7-1 | ENV-1 S offset | CON TP-7 | 0 V |
| 7 | VCO ENV MOD BAL | A2, MOD ENV 0 → 10 uten ny tast | Ingen tonehøydeendring |
| 8 | VCO ENV MOD dybde | ENV-1 S = 10, VCO-1 2' → 16', VCO MOD ENV 10 | **Full envelope flytter VCO 3 oktaver** |
| 9 | X-MOD balanse | A2, CROSS MOD 0 → 10 uten VCO-2-signal | Ingen tonehøydeendring |
| 10 | X-MOD dybde | CROSS MOD 5, VCO-2 firkant LOW FREQ, VCO-1 RANGE 2' → 16' | **CROSS MOD 5 med VCO-2-firkant flytter VCO-1 3 oktaver** |
| 11 | PWM-nivå | C2, PW-fader fullt opp | **Smaleste puls: 30 µs mellomrom** |
| 12 | VCO-nivå | MOD TP-4, A2 | **VCO-1 = 10 Vpp, VCO-2 = 10 Vpp** etter mikseren |
| 13 | VCF key follow | Resonans fullt opp (selvsving), C2 → C4 | **C4 gir nøyaktig 4 ganger frekvensen til C2 (100 %)** |
| 14 | VCF-bredde | C2, CUTOFF 0 → 10 | **Cutoff 0: én periode på 10 div à 1 ms (2 ms) = 100 Hz (50 Hz); cutoff 10: én periode på 10 div à 5 µs (5 perioder på 20 µs/div) = 20 kHz (25 kHz)** |
| 15 | VCF ENV MOD | C2, ENV MOD 0: 0,2 ms/div én periode; ENV MOD 10: 50 µs/div 16 perioder | **ENV MOD 0: 500 Hz; ENV MOD 10 med full envelope: 32 kHz (6 oktaver)** |
| 16 | VCF-stemming | ENV MOD 0, CUTOFF 5 (4), A-tast | **1:1 Lissajous mot 442 Hz** |
| 17 | Resonansnivå | SOURCE MIX VCO-1, CUTOFF 10, A2 (E3) | Bølgeform som i figuren (resonans like under selvsving) |
| 18 | VCA-nivå | C2, MOD TP-6 | **3 Vpp** |
| 19 | VCA-balanse | Tapping av tast | Minimal DC-endring (20 mV/div) |
| 20 | Envelope-tid | ENV-1/ENV-2 ATTACK fullt opp | **Attack = 6 s** (justeres med VR22/VR23) |
| 21 | LFO | CON TP-5, 10 ms/div, RATE fullt opp | **3 hele perioder på 100 ms = 30 Hz**; sagtannens rethet justeres med VR2. **Delay: VCO-en blir modulert ca. 4 s etter tastetrykk** |
| 22 | VCO LFO MOD | VCO LFO MOD 10 | **Lissajous 2:1 på toppen: LFO svinger VCO ±1 oktav (2 oktaver totalt)** |
| 23 | VCF LFO MOD | C2 (C4), TP-6 | **50 % amplitudemodulasjon** av filterutgangen ved innstillingen vist |
| 24 | Støy | VCO-2 RANGE NORMAL | Tette topper ca. 5 Vpp; LOW FREQ uten klipping |
| 25 | Bender | A2 | Ingen tonehøydeendring ved VCO MOD av; VR3: full bender = én periode-forskjell (se figur) |
| 26 | FSK | Tape-utgang | 50 % duty |

## Hva dette betyr for emuleringen

- **Cutoff-loven er gitt eksakt**: 100 Hz → 20 kHz over faderen (tidlig modell), 50 Hz → 25 kHz (sen modell),
  key follow 100 % = 1 okt/okt, ENV MOD 10 = +6 oktaver, cutoff 5 ved A = 442 Hz. Den gamle J8-koden hadde
  anslåtte verdier her.
- **VCO-modulasjonsdybder**: ENV 3 okt, X-MOD 5 = 3 okt med 10 V firkant, LFO ±1 okt.
- **Nivåer**: VCO 10 Vpp inn i mikseren, VCA 3 Vpp ut. **Tider**: attack 6 s, LFO 30 Hz maks, delay ca. 4 s.
- Fadere går via 0–5 V ADC og 8-bit (se firmware v3.1/3.2, som vi nå har).

## Notes from closer reading (Dec 2026)

- **Para 13, key follow:** the panel figure shows KEY FOLLOW at **7.5**. So 100 % tracking (C4 = 4 × C2) is at slider 7.5, and slider 10 is about 133 %. The spec sheet says "0–120 %". The VCF stage will decide this from the schematic.
- **Para 14–16, cutoff:** para 14 is set up with KEY FOLLOW 0 and resonance in self-oscillation. VR19 (width) and VR20 (offset) set 100 Hz at CUTOFF 0 and 20 kHz at CUTOFF 10. Para 16 then readjusts VR20 so that CUTOFF 5 (4 on S/N ··0600 and later) gives 442 Hz.
  - These three points don't lie on a straight octave line. A straight line would give about 1.4 kHz at 5.
  - Either the cutoff fader to CV path on the CON board is not linear, or the para 14 endpoints are only rough checks.
  - This is resolved in the VCF stage by tracing the CON board schematic. The current J8 law (≈15 Hz × 2^(10·x)) is wrong whichever answer turns out to be right.
- **Para 8, 10, 21, 22** are implemented and tested from version 0.8 (tests/CalibrationTests.cpp): VCO ENV 3 oct, X-MOD 0.6 oct/V, LFO 30 Hz max, VCO LFO ±1 oct.
