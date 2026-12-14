# Theme Hospital

Bullfrog's 1997 hospital game on the WHY2025 badge: [CorsixTH](https://github.com/CorsixTH/CorsixTH) 0.70.3 (MIT),
the open source engine for Theme Hospital, in our fork
[sebastius/CorsixTH](https://github.com/sebastius/CorsixTH/tree/why2025) (branch `why2025`). The fork adds a
software renderer (RGB565, no SDL renderer or OpenGL), sounds read from the card on demand instead of all in
memory, and a cursor the platform draws. The rest of SDL 2 and SDL_mixer comes from `components/thsdl`.

Status: prototype. Graphics, sound effects, speech, keyboard and USB mouse work; about 12 frames per second in a
running hospital (9 with a dialog open), 11 in the main menu. No music yet. Speed and memory plans:
[docs/performance-research.md](docs/performance-research.md).

## Game data

You need the original game (for example the GOG version; extract the installer with `innoextract`). Nothing of it
is in this repository or in the web flasher.

| On the card | What |
|---|---|
| `/sd/th/hospital/` | The original game: `DATA`, `DATAM`, `LEVELS`, `QDATA`, `QDATAM`, `SOUND/DATA/SOUND-0.DAT`, `SOUND/MIDI` (`ANIMS` and `INTRO` are the films: not used) |
| `/sd/th/CorsixTH/` | CorsixTH's own files from the fork: `CorsixTH.lua`, `Lua`, `Bitmap`, `Campaigns`, `Levels`, `Graphics` |
| `/sd/th/config/CorsixTH/` | Written by the game: `config.txt` (made on the first start for 640x480), `Saves/` |

`tools/wifi_apps_why2025.py <this computer> com.github.sebastius.themehospital --data <folder>` copies a folder
holding `th/...` over WiFi with SD Fetch.

Savegames of CorsixTH 0.70 on a PC can be copied to `/sd/th/config/CorsixTH/Saves/`.

## Controls

| | |
|---|---|
| USB mouse (bottom USB-C port, a hub needs its own power) | as on a PC |
| Arrow keys | move the pointer (faster while held) |
| Enter / Backspace | left / right mouse button |
| Fn + arrow keys | scroll the hospital |
| Fn + Esc | back to the launcher |

A USB keyboard works too. In a text box (a save name) Enter and Backspace type.

## Building

```
git submodule update --init apps/why-th/corsixth apps/why-th/components/lua/lua \
    apps/why-th/components/lpeg/lpeg apps/why-th/components/lfs/luafilesystem apps/tanmatsu-port-kit
./build.sh                          # output build/why2025/application.bin
TH_AUTOTEST=1 ./build.sh            # testing: clicks into the first level by itself
TH_PROFILE=1 TH_AUTOTEST=1 ./build.sh   # also profiles 30 s of it (local only: links a GPL profiler)
```

`host/` builds the same code as a PC program (`cmake -S host -B host/build -DCORSIXTH_DIR=$PWD/corsixth`), which
writes frames as PPM files and the sound as a WAV file, driven by a script of clicks: for tests without the badge.
