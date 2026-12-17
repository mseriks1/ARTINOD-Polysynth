# Før kommersielt salg: sjekkliste

Status 16.12.2026. Dette er en praktisk oversikt, ikke juridisk rådgivning. Lisenstekstene som gjelder er de som følger med hver avhengighet.

## 1. Lisenser for koden vi bygger på

| Komponent | Lisens | Følger med produktet? | Hva det krever |
|---|---|---|---|
| JUCE 8.0.12 | AGPLv3 eller kommersiell JUCE 8-lisens | Ja | Lukket kildekode krever en betalt eller gratis JUCE-lisens (se under). Uten lisens gjelder AGPLv3, som krever at all kildekode publiseres. |
| VST3 SDK 3.8 (i JUCE) | MIT | Ja | Ta med opphavsrettsmerknaden i en tredjepartsliste. Bruk av VST-logoen følger Steinbergs retningslinjer. |
| AudioUnitSDK (i JUCE) | Apache 2.0 | Ja (AU) | Ta med lisensmerknaden i tredjepartslisten. |
| Øvrige JUCE-avhengigheter vi kan komme til å bruke (zlib, pnglib, HarfBuzz m.fl.) | zlib, MIT, BSD, Apache | Ja | Merknader i tredjepartslisten. |
| Catch2 | BSL-1.0 | Nei, kun tester | Ingenting. |
| pluginval | GPLv3 | Nei, kun CI-verktøy | Ingenting, så lenge det ikke pakkes med. |

ASIO og AAX i JUCE er ikke slått på. AAX (Pro Tools) krever egen avtale med Avid hvis det blir aktuelt.

### JUCE-lisensnivå
Fra [juce.com/get-juce](https://juce.com/get-juce/), lest 16.12.2026. Grensen gjelder omsetning eller finansiering siste 12 måneder.

| Nivå | Pris | Omsetningsgrense |
|---|---|---|
| Starter | Gratis | 20 000 USD |
| Indie | 40 USD/mnd per bruker, eller 800 USD engang | 300 000 USD |
| Pro | 175 USD/mnd per bruker, eller 3 500 USD engang | Ingen |

Starter holder til å begynne med, men lisensen må være på plass (registrert konto) før første salg. Vi bruker JUCE 8, så det er JUCE 8-avtalen som gjelder. Bytter vi til JUCE 9, må den avtalen leses på nytt.

## 2. Signering og distribusjon
- **Apple Developer Program** (99 USD/år): gir sertifikatene «Developer ID Application» og «Developer ID Installer». Uten dem advarer macOS mot pluginen, og Logic kan nekte å laste den.
- **Notarisering**: hver Mac-versjon sendes til Apple med `notarytool` og «staples». Dette kan legges inn i GitHub-bygget når sertifikatet finnes (lagres som hemmeligheter i repoet).
- **Installer**: en signert `.pkg` i stedet for dagens INSTALL.command.
- **Windows** (hvis aktuelt): eget bygg på Windows-maskin i GitHub, og helst et kodesigneringssertifikat for å unngå SmartScreen-advarsler.

## 3. Varemerker og design
- Produktnavn, panel, ikoner, manual og presets skal være egne. Ingen bruk av Roland, Jupiter, JP-8 eller lignende navn, logoer, fonter eller panelgrafikk, heller ikke i presetnavn eller markedsføring.
- Panelet kan følge samme funksjonelle layout og seksjonsrekkefølge som originalen (VCO-1, VCO-2, mikser, filter, VCA, envelopes, LFO, arpeggio), slik andre emuleringer gjør. Grafikk, typografi, farger og logostil lages selv. Det særegne fargeskjemaet og panelets helhetlige utseende kopieres ikke.
- **Produktnavnet «ARTINOD J8» må sjekkes før lansering.** «J8» ligger tett opp til JP-8 / Jupiter-8, og Roland har selv brukt lignende navn (f.eks. JP-08 i Boutique-serien). Et navn som kan forveksles med et kjent varemerke for samme varetype gir risiko for innsigelse, selv med eget merkenavn foran. Få en kort vurdering fra en varemerkejurist, eller velg et navn med større avstand.
- Kildekoden nevner kun generiske kretsbetegnelser i interne kommentarer. Ingen produsentnavn finnes i kode, parametre eller UI (sjekket 16.12.2026).
- Søk opp produktnavnet hos [Patentstyret](https://search.patentstyret.no/) og [EUIPO](https://euipo.europa.eu/eSearch/) før lansering, og vurder å registrere det.
- Plugin-ID-ene (`Artn` / `Apl8`) må aldri endres etter første utgivelse, ellers mister kundene prosjektene sine.

## 4. Salg og drift
- Kopibeskyttelse og lisensnøkler (egen løsning eller tjeneste).
- Betalingsløsning som håndterer MVA internasjonalt (f.eks. Paddle eller FastSpring som «merchant of record»), eller egen registrering for MVA i Norge og EU.
- Sluttbrukeravtale (EULA), personvernerklæring og tredjepartsliste i installeren og i «Om»-vinduet.

## Før salg: fjern referanselyder

- `plugin/src/Presets.cpp`: `kReference` og `kReferenceInit` ("REF Reso Pad" og "REF Default",
  bank 4 nr. 1 og 2) er lest av et
  skjermbilde av en annen produsents emulering, kun for intern A/B-sammenligning. Fjernes før
  utgivelse.
- **REF-banken** (knappen «REF» i patch-stripen): `plugin/src/ReferencePatches.h`,
  `docs/reference/jp8-factory.csv`, `tools/gen_reference_patches.py`, `refButton` i
  `PluginEditor`, `loadReference`/`getReferenceName` i `PatchBank`, `isReferenceLoaded` og
  `ARTINOD_AUDIT_REF` i `PluginProcessor`. 64 innstillinger lest av originalens fabrikkark for
  intern sammenligning med opptak. Alt merket «INTERNAL REFERENCE ONLY» skal ut før salg.
