# One Must Fall 2097

The 1994 robot fighting game by Diversions Entertainment, freeware since 1999, on the WHY2025 badge:
[OpenOMF](https://github.com/omf2097/openomf) (MIT) in our fork
[sebastius/openomf](https://github.com/sebastius/openomf/tree/why2025) (branch `why2025`), which adds a software
renderer and a software mixer for platforms without OpenGL and SDL.

## Game data

The game's files (`openomf-assets.zip` from [omf2097.com](https://www.omf2097.com/pub/files/omf/openomf-assets.zip))
go into `/sd/omf/resources`, together with OpenOMF's own `openomf.bk` (from `openomf/resources`) and the language
files `ENGLISH.DAT2`, `GERMAN.DAT2`, `DANISH.LNG` and `DANISH.LNG2` (made from `openomf/resources/*.TXT` with
OpenOMF's `languagetool`). Settings, saves and the log are written to `/sd/omf`.

## Keys

| | Player 1 | Player 2 |
|---|---|---|
| Walk, jump, crouch | arrow keys (two at once for diagonals) | W A D X, Q E Z C diagonals |
| Punch | Enter | Left Shift |
| Kick | Right Shift | Left Ctrl |

Esc opens the menu in a fight, Fn + Esc goes back to the launcher.

## Building

```
./build.sh why2025        # or tanmatsu; output build/<device>/application.bin
OMF_AUTODEMO=1 ./build.sh # testing: skips the intro and starts DEMO by itself
```

Run `git submodule update --init apps/why-omf/openomf apps/why-omf/components/libxmp/libxmp
apps/why-omf/components/enet/enet` first. libxmp is the full player (OpenOMF's music is in the PSM format); ENet is
for network play (untested).

Not yet: saved settings (no libconfuse), game pads, mods.
