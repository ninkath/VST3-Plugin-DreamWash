# DreamWash

VST3-plugin for Windows med fire pedaler på et trebord. Sammen lager de en dream pop-/shoegaze-vask. Hver pedal kan også brukes alene.

Signalet går fra høyre mot venstre, som på bildet:

`gitar inn > TVILLING > NORDLYS > EKKO > NATT > ut`

## Bygge

1. Legg innholdet i denne mappen i roten av et GitHub-repo. Mappen `.github` må være med.
2. Push. Bygget starter av seg selv under **Actions**.
3. Last ned `DreamWash-Windows-VST3` nederst på siden for det ferdige bygget.
4. Pakk ut, og kopier hele mappen `DreamWash.vst3` til `C:\Program Files\Common Files\VST3\`.
5. Skann plugins på nytt i DAW-en.

Bygge lokalt på Windows (Visual Studio 2022 og CMake):

```
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --target DreamWash_VST3
```

## Pedalene

### TVILLING (lilla): parallell modulator
Primærstemmen er tremolo, chorus eller phaser. Sekundærstemmen er tremolo eller chorus og går parallelt.
SECONDARY styrer volum, hastighet, dybde og forsinkelse for sekundærstemmen samtidig. Helt nede hører du bare primærstemmen. Sekundærstemmen går raskest når primær-LFO-en er på toppen.

### NORDLYS (svart/rød): dynamisk delay og reverb
SENS bestemmer hvor mye anslaget påvirker lyden.

| Bryter | Valg |
| --- | --- |
| Delay MODE | MOD: mer pitch-svai ved hardt anslag. S/H: trinnvis filter. OCT: lys oktav når tonen dør ut |
| DIVISION | 1/4, punktert 1/8 eller 1/8 av TIME |
| ORDER | Delay inn i reverb, eller omvendt |
| Reverb MODE | MOD: bevegelse. LP: åpner ved hardt anslag. HP: kutter bass ved hardt anslag |

### EKKO (hvit): tape-ekko
Opptil 1,5 sekunder. DUAL gir to forskjøvne ekkolinjer, og PING er ping-pong. DEPTH styrer både tape-wow og flange. FEEDBACK over 100 % gir selvsvingning.

### NATT (blå): stor stereoreverb
PLATE eller CATHEDRAL. PITCH legger oktav ned, detune, kvint eller shimmer inn i reverb-halen. SWELL toner inn klangen etter hvert anslag. DECAY på maks er nesten uendelig.

## Bruk

- Fotbryteren slår pedalen av og på. Ekko og klang i NORDLYS, EKKO og NATT ringer ut når du slår av.
- Treklossene er presets. **the wash** er hele lyden. **just rhythm** er chorus, kort delay og litt klang. **yes, shimmer** er en svevende pad. Et klikk overskriver innstillingene.
- Dobbeltklikk på en knott for å nullstille den.
- Dra i nederste høyre hjørne for å endre størrelse.
- Pluginen har ingen forsterkersimulering. Sett den etter en amp-sim, helst med clean lyd. Bruk stereospor.

## Lisenser

Pluginen bruker [JUCE](https://juce.com), som er lisensiert under AGPLv3 eller kommersiell lisens. Skriftene i `Assets/Fonts` har SIL Open Font License.
Navn, grafikk og DSP er egne. Prosjektet er ikke tilknyttet noen pedalprodusent.
