# Voice-kortet: signalvei og komponentverdier

Kilde: service-manualen, side 12–13 (MODULE BOARD CIRCUIT DIAGRAM, OPH124, "Voice A").
Alle verdier er lest direkte fra skjemaet. "MF" betyr metallfilm (presisjon), "BP" bipolar
elko, "TSP102"/"ERS-B33x" er tempco-motstander. Der skjemaet ikke kan leses sikkert, står
det **(usikkert)**.

Spenninger: ±15 V forsyning, +10 V referanse, -5 V, +13/-13 V til OTA-ene.

Hver seksjon har tre deler: hva kretsen er, verdiene, og hva det betyr for lyden
(det modellen må gjenskape).

---

## 1. VCO-1 kjerne (IC1A, IC2 3046, TR1A, IC3A, TR2A, IC4A)

**Krets.** Klassisk sagtannkjerne med eksponentialomformer og integrator:

- CV-summering i IC1A (4558, inverterende): KCV via R46A 100k MF, VCO-modulasjon via R98A
  100k MF, krysmodulasjon/bend via R4A 220k MF, tune via R3 100k MF (VR1A 100kB, R1A 100k,
  R2A 2.2k). Tilbakekobling R6A 19k MF + VR2A 2kB (WIDTH = V/okt-skalering), C1A 0.01 µF
  i parallell (glatter CV, hjørne ca. 800 Hz).
- Utgang via R7A 10k MF til spenningsdeler R13 390 MF + R15 TSP102 (1k tempco) til basen på
  3046-paret (IC2). R14 3.3k MF til jord.
- Eksponentialomformer: 3046 transistorpar med referansestrøm fra R9A 470k MF og
  servo IC1A(B-del) med C4A 0.001 µF, R11A 4.7k, R8A 470k.
- Høyfrekvens-kompensasjon: R5A 820k MF fra emitternoden tilbake til summeringen,
  TR1A med R10A 2.2k MF + VR3A 5kB (LINEARITY).
- Integrator IC3A (TL082/4558): C6A 1000 pF (polystyren) i tilbakekoblingen. Utladning via
  JFET TR2A (2SK30A-GR) i serie med R17A 270 Ω. C7A 10 pF kompensasjon, D20A klemmer.
- Komparator IC4A med R18A 1.8k inn, positiv tilbakekobling C8A 15 pF og R20A 10k MF/R19A
  3k MF, D1A til JFET-gaten, R16A 4.7k.

**Bølgeform ut:** sagtann 0 V til -10 V (TP-merket på skjemaet).

**Betydning for lyden:**
- Resettiden er ikke null: C6A (1 nF) utlades gjennom R17A 270 Ω + JFET Ron (ca. 100–200 Ω),
  tau ca. 0.4 µs, og komparatoren holder pulsen i noen µs (C8A 15 pF). Ved høye toner gir
  dette en kort, avrundet flanke og en liten frekvensavhengig nedstemming.
- C1A gjør at rask FM (krysmod) får en lavpass ved ca. 800 Hz før expo-omformeren.
- Krysmod går inn i *eksponentiell* FM (summeres før 3046), ikke lineær.

## 2. VCO-1 bølgeformer (TR3A, TR4A, IC5, IC6A/B, IC7 4052)

- **Trekant:** sagtannen inn via TR3A/TR4A (2SA1015/2SC1815) med R23A 22k, R25A 10k,
  R26A 4.7k, R34A 15k, R24A 30k, R28A 30k, inn i IC5 med R27A 15k, R29A 10k, C16A 100 pF.
  Dette er en transistorbasert helbølgelikeretter (fold) av sagtannen. Utgang 0 til +10 V.
  *Lyd:* toppunktet i trekanten blir litt avrundet der transistorene bytter, og C16A
  (100 pF·10k = 1 µs) runder av spissen litt ekstra. Gir mindre høye overtoner enn en perfekt
  trekant.
- **Firkant:** IC6A komparator mot sagtannen, terskel fra R21A/R42A 22k (midtpunkt),
  diode D2A og R33A 4.7k/R40A 10k. Utgang 0 til +10 V.
- **Puls:** IC6A (andre halvdel) sammenligner sagtannen med PWM-spenning via R22A 22k,
  R31A 150k(usikkert)/R22A; utgang via R41A 4.7k, D3A, R39A 10k. 0 til +10 V.
- **Velger:** IC7 (4052) analog multiplekser, X1 = sagtann (via R30A 10k), X2 = firkant,
  X3 = puls, X0 = trekant.

## 3. VCO-2 kjerne og bølgeformer (IC9A, IC10 3046, TR7A, IC11A, TR8A, IC12A, IC13A/B, IC14 4052)

- Samme kjerne som VCO-1 (R57A 820k, R62A 2.2k, VR6A 5kB, C23A 1000 pF, R70A 1.8k, D21A,
  C24A 10 pF, R72A/R71A, C25A 15 pF). Tune VR4A, R53A/R55A 100k, R54A 2.2k, R58A 19k + VR5A.
- **Sync (VCO-2 synkes til VCO-1):** VCO-1s resetpuls differensieres av C17A 33 pF og driver
  TR6A/TR9A (R232A 22k, R44A 100k, R51A 22k, D6A) som tvinger VCO-2s integrator til reset.
- **Sinus:** sagtannen foldes først (TR10A/TR11A med R74A 22k, R78A 4.7k, R80A 15k, R77A 10k,
  R76A 39k, R79A 120k, R81A 47k, D9A diodepar, R89A 240k(usikkert)), så inn i IC13A med
  R82A 100k og C30A 100 pF. Diodeparet D9A og differensialparet gjør trekant om til en
  tilnærmet sinus, ±5 V. *Lyd:* ikke en ren sinus; noen få prosent 3. harmoniske.
- **Firkant/puls:** IC13A(B) komparator mot PWM (R73A 22k, R88A 22k), D8A, R84A 4.7k,
  R87A 10k. 0 til +10 V.
- **Støy:** D5A (støydiode) med R52A 22k, forsterket til ca. 10 Vpp.
- **Velger:** IC14 (4052): X0 sinus, X1 sagtann (R75A 10k), X2 puls, X3 støy.

## 4. VCO-modulasjon (IC22A BA662, IC19, IC16/IC17 4053)

- LFO/ENV-1 går inn i OTA IC22A (BA662) med R123A 180k, R121A/R122A 330 deler. Mengde styres
  med strømmen gjennom TR15A (R119A 22k). Balansetrim VR8A 100kB/R120A 4.7M.
- Strøm-til-spenning i IC19 med R107A 47k MF og C37A 0.01 µF (hjørne ca. 340 Hz). Balanse
  VR7A 100kB/R106A 4.7M.
- IC16/IC17 (4053) velger VCO-1, VCO-2 eller begge; R231A/R230A 10k MF inn på R98A/R96A.
- *Lyd:* modulasjonen går gjennom en OTA (myk metning ved store mengder) og et lavpass på
  ca. 340 Hz. Rask LFO-firkant får avrundede flanker.

## 5. PWM (IC20A BA662, IC21, IC23)

- Kilde (LFO, ENV-1 eller manuell) velges i IC23 (4053), R110A 39k inn i OTA IC20A med
  R112A/R113A 1k. Mengde via TR14A (R114A 22k, VR12A 10kB).
- IC21: R115A 33k MF med 0.01 µF → lavpass ca. 480 Hz. R111A 100k MF.
- Til pulskomparatorene i begge VCO-er via R22A/R31A (VCO-1) og R73A/R88A 22k (VCO-2).

## 6. Kilde-mikser (IC8A, IC15A, IC18A BA662, IC24 TL082)

- Hver VCO-utgang (10 Vpp) går inn i en BA662 OTA via 100k (R36A/R85A) med 470 Ω til jord på
  begge innganger (R37A/R38A, R91A/R90A). Det gir ca. 47 mVpp differensielt inn på OTA-en
  (±23 mV), dvs. tanh-argument opp til ca. ±0.45. *Hørbar myk kompresjon og litt 3.
  harmoniske.*
- Nivå: TR5A (VR13A 10kB, R43A 22k) og TR12A (VR15A 10kB, R92A 22k) setter OTA-strømmen.
  SOURCE MIX krysstoner mellom disse.
- Strømmene summeres i IC24 (TL082) med R130A 100k og C43A 10 pF (lavpass ca. 160 kHz).
  Kalibrering: én VCO, fullt nivå, firkant = 10 Vpp på TP4A.
- **X-MOD:** IC18A (BA662), R102A 100k, R104A/R103A 330, R101A 3.3M/VR10A (balanse),
  mengde via TR13A (VR11A 22kB, R105A 18k). Utgangen går til VCO-1s CV-summering.

## 7. HPF (IC26A BA662, TR19A, C45A)

- OTA-C høypass av typen "signal på kondensatorens bunn": IC24-utgangen går til bunnen av
  C45A 680 pF. Toppen av C45A er OTA-utgangen, bufret av FET-følgeren TR19A (R144A 33k).
- Tilbakekobling: bufferutgangen via R141A 150k til OTA-inngang (R142A 470 til jord),
  R143A 470 på den andre inngangen. Deler 470/150470 = 0.0031.
- Frekvens via TR18A (R132A 1M, R140A 22k) fra HPF-potten.
- *Lyd:* første ordens høypass. OTA-en ser bare 0.3 % av signalet, så den er nesten lineær.
- Utgang: R145A 150k til VCF. I tillegg en gren C46A 0.1 µF → R137A 150k / R138A 10k →
  R136A 100k → resonans-OTA-en (se 8.3).

## 8. VCF (IC27A IR3109, IC25A BA662 resonans)

### 8.1 Fire trinn
IR3109 inneholder fire OTA-er med bufferutganger. Hvert trinn er koblet som et
**inverterende lavpass** med lokal tilbakekobling:

| Trinn | Inngang | Tilbakekobling | Til jord | Kondensator |
|---|---|---|---|---|
| 1 (pin 2→4) | R145A 150k fra HPF | R146A 68k fra pin 4 | R139A 560 | C47A 240 pF (pin 3) |
| 2 (pin 5→7) | R147A 68k fra pin 4 | R149A 68k fra pin 7 | R148A 560 | C48A 240 pF (pin 6) |
| 3 (pin 10→12) | R150A 68k fra pin 7 | R154A 68k fra pin 12 | R155A 560 | C50A 240 pF (pin 11) |
| 4 (pin 13→15) | R153A 68k fra pin 12 | R151A 68k fra pin 15 | R152A 560 | C49A 240 pF (pin 14) |

TP5A = pin 7 (2-polet utgang, 12 dB). Pin 15 = 4-polet utgang (24 dB).

- OTA-inngangen er noden med 560 Ω til jord. Spenningen der er ca.
  0.0081·(V_inn + V_ut) for trinn 2–4, og 553·(V_inn/150k + V_ut/68k) for trinn 1.
- Trinn 1 har DC-forsterkning -68/150 = **-0.45**. Trinn 2–4 har -1. Totalt +0.45 (fire
  inverteringer).
- *Lyd:* hver OTA er et differensialpar (tanh). Med 10 Vpp inn er nodespenningen ca. ±18 mV
  (tanh-argument ±0.36). Det gir myk metning først og fremst på høye frekvenser over
  cutoff, der forskjellen mellom inn og ut er størst. Ved resonans vokser nivåene og alle
  trinn presses mer.
- Cutoff-strømmen kommer fra pin 16 via R157A 27k + R156A ERS-B33G-561 (tempco) fra IC33
  (CV-summering), med R181A 68k, R185A 1M, VR20A 100kB (VCF TUNE).

### 8.2 Resonans
- 4-polet utgang (pin 15) → R135 100k → C44A 0.47 µF/50 V BP → pin 2 på IC25A (BA662), med
  R134A 1.5k til jord. Deler 1.5k/101.5k = **1/67.7**.
- IC25A-utgangen går tilbake til trinn 1-noden (pin 2 på IR3109), dvs. negativ
  tilbakekobling som strøm.
- Mengde: TR17A (R131A 15k, VR14A 10kB RESO) setter OTA-strømmen.
- *Lyd:* resonans-OTA-en metter når 4-polet utgang passerer ca. ±3.5 V
  (V/67.7 > 2·Vt). Det er dette som setter amplituden på selvsvingningen og gjør at
  resonansen "runder av" i stedet for å klippe.

### 8.3 Bass-kompensasjon (viktig)
- Pin 3 på IC25A (den andre inngangen) får **inngangssignalet**: HPF-utgang → C46A 0.1 µF →
  R137A 150k / R138A 10k (deler 1/16) → R136A 100k → pin 3 med R133A 1.5k til jord.
- Resonans-OTA-en forsterker altså *forskjellen* mellom utgangen og en skalert kopi av
  inngangen. Når resonansen skrus opp, legges en del av inngangssignalet tilbake i
  filteret og kompenserer for bassen som ellers forsvinner.
- SPICE-simuleringen (`spice/vcf.cir`) viser effekten: ved resonans-sløyfeforsterkning 3.8
  faller bassen (50 Hz) med 10.3 dB med kompensasjonen, mot 13.6 dB uten. Kompensasjonen
  gir altså ca. **3.3 dB mer bass** ved høy resonans. Dette manglet helt i 0.4.0.

### 8.4 12/24 dB
- D11A/D12A og JFET-ene TR20A/TR21A (R159A/R158A 1M) velger pin 7 eller pin 15 som utgang.
- Begge går via C52A/C51A 1 µF BP og R161A/R160A 100k til VCA-OTA-en.

## 9. VCF CV (IC31A, IC32A BA662, IC33, IC40, TR26A)

- ENV-modulasjon: IC32A (BA662) med R178A 150k, R174A/R175A 470, mengde via TR23A
  (VR21A 10kB, R182A 18k), R180A 180k.
- LFO-modulasjon: IC31A (BA662) med R168A 68k, R173A/R176A 470, mengde via TR22A
  (VR16A 10kB, R167A 22k).
- Key follow: TR24A (R190A 82k, R179A 2.2k) og IC40 med R177A 68k, R225A 10k, R226A 4.7k,
  R227A 100k, R228A 100k.
- ENV-polaritet: TR26A (JFET) + IC40 som inverterer/følger (TP8A viser ±10 V).
- Summering i IC33 → R157A 27k → R156A tempco → IR3109 pin 16 (eksponentiell strøm).

## 10. VCA (IC28A BA662, IC29 4558, IC34A, TR30A)

- Filterutgang → C52A/C51A 1 µF BP → R161A/R160A 100k → IC28A pin 2/3 med R162A/R163A 470.
  Deler 1/213: 4.5 Vpp blir ca. 21 mVpp (nesten lineært).
- Balansetrim VR17A 100kB/R164A 4.7M.
- IC29 (4558): R165A 100k, C53A 15 pF → R166A 2.2k → OUT A.
- Kalibrering: VCO-1 eller 2 firkant, HPF 0, VCF 10, RESO 0 gir **3 Vpp** på TP6A.
- Styring: ENV-2 (eller gate) via IC37 og D16A/D17A, R205A 33k, R204A 39k → TP7A (0–10 V) →
  IC34A (R186A/R187A 470, R188A 100k) → TR30A → OTA-strøm. Lineær styring.
  LEVEL: VR18A 47kB, R189A 56k, TR25A.
- *Lyd:* lineær VCA, ingen eksponentiell kurve i selve VCA-en; envelope-formen kommer fra
  IR3R01.

## 11. Envelopes (IC39A og IC36A IR3R01)

- IR3R01 er en Roland-spesialkrets (ADSR). Tidskonstantkondensator C59A/C56A 0.068 µF,
  C58A/C55A 0.0033 µF.
- A, D, R styres med spenning via R212A 22k, R213A 19k MF, R214A 19k MF (ENV-1) og R196A–
  R198A (ENV-2). S via R215A/R199 4.7k.
- Tidsområde kalibreres med R216A ERS-B33J-122 (tempco), R217A 390k, R218A 1.5M, VR22A
  100kB.
- Key follow: IC38A/IC35A med R207A 10k, R208A 27k, R211A 56k, C57A 47 pF, R209A 100k,
  R210A 10k, TR28A/TR27A.
- Gate fra TR16A (R127A–R129A), 0/15 V.
- Utgang 0–10 V.
- *Lyd:* innmaten i IR3R01 står ikke i manualen. Kjent oppførsel: RC-kurver (eksponentielle
  segmenter), attack lader mot et mål over toppen og bytter til decay ved terskel, tider
  eksponentielt styrt av CV. Modellen her blir atferdsbasert og kalibreres mot
  tidsområdene i manualen.

## 12. Verifisering

| Måling | SPICE | DSP-modell |
|---|---|---|
| DC-forsterkning gjennom VCF | -6.9 dB (0.45) | -6.9 dB |
| Bass 50 Hz, k = 3.8 | -17.2 dB | -16.9 dB |
| Toppen ved cutoff, k = 3.8 | +10.1 dB | +10.8 dB |
| Selvsvingning, k = 4.5 | 2.37 V topp, 904 Hz | 2.36 V topp, 921 Hz |
| 3. harmoniske, 10 Vpp sinus 200 Hz, fc 500 Hz, k 3 | -53.2 dB | -53.3 dB |

Alle 40 punktene i `tests/data/vcf_ac_spice.csv` ligger innenfor 0.4 dB (1 dB på flankene av
toppen nær selvsvingning). Testene ligger i `tests/CircuitTests.cpp`.

## 13. Hva som må endres i modellen

1. Hele stemmen regnes i volt med de faktiske nivåene (10 Vpp VCO, 10 Vpp etter mikser,
   3 Vpp ut av VCA).
2. Mikseren: OTA med tanh og 470/100k-deler per VCO, sum i transimpedans.
3. HPF: OTA-C høypass som beskrevet.
4. VCF: fire inverterende OTA-trinn med lokal tilbakekobling og 68k/560-skalering, tanh i
   hvert trinn, inngangsforsterkning 0.45, resonans-OTA med egen tanh og
   **bass-kompensasjon** fra inngangen.
5. VCA: OTA med 470/100k-deler, lineær styring.
6. VCO: endelig resettid, avrundet trekant, transistor-sinus, CV-lavpass (C1A) før expo,
   krysmod som eksponentiell FM gjennom 800 Hz-lavpass.
7. Modulasjon: OTA-metning og 340 Hz / 480 Hz lavpass på VCO-mod og PWM.
8. Hvert trinn verifiseres mot SPICE-simulering av samme krets (`spice/`).

**Status 0.5.0:** punkt 1–5, sinus-formeren og lavpassene i punkt 6–7 er gjort. Gjenstår:
endelig resettid og avrundet trekant i VCO-kjernen, OTA-metning i modulasjonsveiene,
IR3R01-envelopes og LFO-en.
