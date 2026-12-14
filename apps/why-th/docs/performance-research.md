# Prestatie-onderzoek Theme Hospital (CorsixTH op de WHY2025-badge, ESP32-P4 v1.0)

Doel: zo veel mogelijk beelden per seconde, en genoeg geheugen voor een vol ziekenhuis.
Bijgehouden zodat onderzoek niet dubbel gebeurt. Per item: wat, uitkomst, status.

## Uitgangssituatie (14 dec 2026)
- CPU 2x 360 MHz (alleen een FPU voor `float`; `double` gaat via software in de ROM), PSRAM 32 MB op 150 MHz,
  L2-cache 256 KB.
- Spel op core 0 (taak `th`). Core 1: presenteren (PPA schaalt 640x480 naar 720x540), invoer (100 Hz), geluid.
- Het spelbeeld (640x480 RGB565, 600 KB) staat in PSRAM, drie stuks (tekenen / klaar / getoond).
- CorsixTH: ~130.000 regels Lua (spelregels, interface) en ~30.000 regels C++ (tekenen, kaart, padzoeken,
  geluid).

## Meten
- `TH_PROFILE=1 TH_AUTOTEST=1 ./build.sh`: de klikroute (muziekmelding weg, Campagne, Start, welkomstvenster dicht
  op 20 s) en daarna 30 s meten van het lopende spel.
  - `/sd/th/profile.bin`: C-profiel van de port-kit (tpk_profiler, GPL, alleen lokaal). Rapport:
    `apps/tanmatsu-port-kit/tools/profile_report.py profile.bin build/why2025/application.elf`.
  - `/sd/th/luaprof.txt`: Lua-profiel (`main/luaprof.c`). Elke milliseconde gaat naar de Lua-functies op de stapel
    bij de volgende count-hook. Let op: tijd in C (bijvoorbeeld `map:draw`) komt bij de eerstvolgende Lua-functie
    terecht. Zo leek `class.is` 27% te kosten: dat was de kaarttekening die er net voor liep.
- De beelden per seconde staan elke 10 s in het seriële log (`th-platform: ... frames/s`), met vrij PSRAM.
- Op de pc (`host/`): schermafdrukken voor en na een wijziging vergelijken. Het spel is daar deterministisch, dus
  ze moeten pixel voor pixel gelijk zijn.

## Waar de tijd heen gaat (lopend ziekenhuis, eerste level, ~12 fps)
| Onderdeel | Aandeel |
|---|---|
| Tekenen (kaart, vensters, onderpaneel), werk in C++ | ~75% |
| Spellogica in Lua (`world:onTick`: patiënten, personeel, klok) | ~13% |
| Warmtesimulatie (`level_map::update_temperatures`) | ~10% (C-profiel) |
| Lua garbage collector | ~5-10% |

Tekenen is per pixel duur (~20 cycli) omdat het spelbeeld in PSRAM staat: elke pixel die getekend of gemengd wordt
gaat over de PSRAM-bus.

## Geprobeerd: werkt
| Wat | Uitkomst |
|---|---|
| Warmtesimulatie in gehele getallen in plaats van `double` (zelfde uitkomst) | zie hieronder samen |
| Scherm leegmaken met de PPA in plaats van de CPU | |
| Sprites: per rij eerste/laatste zichtbare kolom, 4 doorzichtige pixels tegelijk overslaan; gespiegelde en hergekleurde sprites ook via de snelle route | |
| Geen `double` bij rechthoeken op schaal 1 | |
| Samen | level met welkomstvenster 6,8 -> 8,7 fps |
| Lua-GC `pause` 110% -> 125% (geluidscache 4 -> 2 MB voor de ruimte) | 8,7 -> 9,3 fps |
| Aanwijzer apart getekend door de presenteertaak (60 Hz, los van het spel) | muis vloeiend, ook bij lage fps |
| Tekenen in stroken: opdrachten opnemen, per strook afspelen in intern RAM, strook met `memcpy` naar het beeld (1 buffer van 32 rijen) | lopend spel 12 -> 13,9 fps; `memcpy` naar PSRAM kost dan 9% |
| Zelfde, strook naar het beeld met DMA (`esp_async_memcpy`, AXI-GDMA) terwijl de volgende strook in een tweede buffer getekend wordt (2 x 16 rijen, 40 KB) | lopend spel 13,9 -> ~15,5 fps, met venster 9,3 -> ~12, hoofdmenu 11 -> ~19 |

## Geprobeerd: werkt niet / niet doen
| Wat | Waarom |
|---|---|
| Lua vervangen door C++ | Gemeten: Lua-logica is ~13%. Hooguit 12 -> 14 fps voor maanden werk, en savegames (Lua-toestand) breken. |
| LuaJIT | Bestaat niet voor 32-bits RISC-V. |
| Het originele `HOSPITAL.EXE` in why-pc (tiny386) | Emulatie van een 386 haalt geen Pentium; waarschijnlijk trager dan CorsixTH. Niet geprobeerd. |
| `setPosition` van de cursor als warp behandelen | Eindeloze lus (warp -> beweging -> setPosition): het spel tekende nooit meer. |
| Stroken naar het beeld kopiëren met de PPA (niet-blokkerend) | 6 fps: elke strook wacht achter het schalen van het vorige beeld voor het scherm (zelfde PPA). AXI-GDMA gebruiken. |

## Plannen
1. **Tekenen in stroken: gedaan** (zie boven). Nog te proberen: grotere stroken (minder overhead per strook) als er
   intern RAM vrijkomt; de sprites zelf staan nog in PSRAM (het lezen ervan is nu de grootste tekenpost).
2. **Informatievensters**: met een venster open (bijvoorbeeld het welkomstvenster) zakt het van ~12 naar ~9 fps.
   Het venster tekent elk beeld zijn tekst opnieuw. De tekst één keer naar een bitmap tekenen en die hergebruiken.
3. **Warmtesimulatie** (~10%): `thermal_neighbour` per tegel en per buur; de grenscontrole en de takken kunnen
   eruit. De uitkomst moet gelijk blijven (savegames).
4. **Afval per beeld in Lua**: `Window:draw` maakt voor elk paneel elk beeld een nieuwe tabel
   (`{ flags = ..., scaleFactor = s }`). Hergebruiken scheelt GC-werk.
5. **Geheugen**: in het begin van een level is er 3-4 MB PSRAM vrij; een vol ziekenhuis gebruikt meer (nog niet
   gemeten; graag met een savegame van een druk ziekenhuis).
   - Rijgrenzen van sprites in `uint8_t` waar de sprite smaller dan 256 pixels is (scheelt ~350 KB).
   - De kaart (`level_map::set_size`) houdt 2x 1,88 MB vast.
   - Lua-heap is de grootste post (~14 MB); GC-instelling is een afweging tussen snelheid en ruimte.
6. **Muziek**: de MIDI-nummers (`SOUND/MIDI/*.XMI`) hebben een synthesizer nodig. Nog te kiezen (bijvoorbeeld een
   kleine software-synth met een eigen klankbank, of OPL-emulatie zoals het origineel op een AdLib-kaart).
