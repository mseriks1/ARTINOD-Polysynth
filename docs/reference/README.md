# Referansebank (intern, skal ikke selges)

`jp8-factory.csv` er de 64 fabrikklydene (11–88) lest av de originale patch-arkene (PDF, 65 sider)
med bildeanalyse og kontrollert for hånd der avlesningen var usikker. Kun for A/B mot opptak av
originalen. Fjernes før salg, se `docs/COMMERCIAL.md`.

- Fadere: 0..1 (panelets 0..10), nøyaktighet omtrent ±0,05.
- Knapper: vinkel → valg. `vco2Range` i halvtoner, `vco2Fine` i cent (grovt, ±10 ct).
- Håndkontrollert: 46 LFO-bølge (sinus), 76 VCO-2 +10 halvtoner (arket sier «tune to a flatted seventh»).
- Arkene sier ikke noe om nøyaktig tid per faderposisjon; tidslovene er våre egne (service-manualens justeringspunkter).
- Noen ark har håndskrevne stemmeanvisninger (f.eks. 75/76). Dem må man stille selv.

Endre CSV-en og kjør `python3 tools/gen_reference_patches.py` for å lage `plugin/src/ReferencePatches.h` på nytt.
