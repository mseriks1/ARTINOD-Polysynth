# Modulkontroller, interface-kort og LFO

Kilde: service-manualen, blokkdiagrammer (s. 7), interface-kortet (s. 14–15) og
modulkontrolleren (s. 11), justeringsprosedyrer (s. 27–30).

## 1. Styrespenninger fra skyverne (MOD-CON)

- Skyverne leses av CPU-en og lagres i RAM (IC49) som to 4-bits halvdeler, dvs. **én byte
  per parameter**.
- Bytene går gjennom en **8-bits D/A-omformer** (IC34, IC39, IC26), demultiplekses (4051
  IC28–30) og holdes i sample & hold-kretser (op-amp + kondensator) til neste oppdatering.
- *Lyd:* hver skyver har 256 trinn. Cutoff over ca. 10 oktaver gir trinn på ca. en halv
  halvtone. Når en skyver beveges, oppdateres verdien i trinn i takt med CPU-ens skanning.
- *Modell (0.6.0):* alle kontinuerlige patch-parametre kvantiseres til 256 trinn og
  oppdateres én gang per lydblokk (vanligvis 3–10 ms). Den eksakte skanneperioden står ikke i
  manualen.

## 2. Tonehøyde (interface-kortet)

- Tangent-CV lages av en 12-bits (senere 14-bits) DAC (AM6012) og fordeles til 16 S/H
  (4051 IC25/26) for de 8 stemmene × 2 VCO-er.
- **Portamento:** hver tangent-CV går gjennom en op-amp (IC27/28 TL082) som driver en OTA-celle
  i IR3109 (IC29) via 56k/560 Ω, inn i C41 0.1 µF. Utgangen føres tilbake til op-ampens
  inngang. Op-ampen går i metning så lenge tonehøyden ikke er fremme, og OTA-en leverer da
  konstant strøm. *Lyd:* glidningen går med **konstant hastighet** (lineært i oktaver), så et
  stort intervall tar lengre tid enn et lite. 0.4.0 brukte eksponentiell glidning; 0.6.0
  bruker konstant hastighet. Hastighetsområdet er antatt (5 ms til 3 s per oktav).

## 3. LFO (MOD-CON, IC5–IC8)

- Kjerne: BA662 OTA (IC8) som lader C8 0.047 µF via JFET-følger TR10, med Schmitt-komparator
  IC7 (R64 33k, R65 150k). Gir trekant og firkant.
- Frekvens: eksponentialomformer TR11/TR12 med tempco R77 ERS-B33G561, RATE VR3 100kB.
- **Sinus:** trekanten formes av diodeparet D9/D10 (R49 15k, R50 4.7k, R51 56k) – ikke en ren
  sinus.
- Sagtann (IC6 med JFET TR9), firkant, og tilfeldig (S/H av støy).
- Velger IC5 (4052), utgang via R47 47k til IC6 med R48 100k og C89 0.001 µF: **1.6 kHz
  lavpass** som runder flankene på firkant og S/H.
- **LFO-forsinkelse:** gate-puls (C54 0.015 µF, TR27) nullstiller C20 0.068 µF. OTA-en IC17
  lader den med strøm satt av TR25/TR26 (DELAY-skyveren). Spenningen styrer LFO-nivået via
  OTA IC16 (TR23). *Lyd:* LFO-en tones inn med jevn hastighet og runder av mot slutten.

## 4. Envelopes

- Justering 20 ("Envelope total time"): med ATTACK på 10 trimmes VR22/VR23 til **6 s
  attack**. Brukes nå som maks attack (manualens spesifikasjon sier 1 ms–5 s).
- Kurven på justeringsbildet er konveks (rask stigning som flater ut), som en RC-lading mot et
  mål over toppen. Modellen beholder dette.
- Decay og release har egne inngangsmotstander (19k mot 22k for attack), men området deres
  står ikke i manualen. Beholdt 1 ms–5 s som antakelse.
