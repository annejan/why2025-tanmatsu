# MMBasic

A modern BASIC on the WHY2025 badge: [MMBasic](https://mmbasic.com/) by Geoff Graham and Peter Mather, in the
Linux port [MMB4L](https://github.com/thwill1000/mmb4l) by Thomas Hugo Williams (v0.8). It works as on the
[PicoCalc](https://www.clockworkpi.com/picocalc): the screen is the console, 320×320 pixels shown twice as big,
40 columns by 26 lines.

What it has:

- Structured BASIC: `SUB` and `FUNCTION`, `DO`/`LOOP`, `SELECT CASE`, local variables, integers (64 bit),
  doubles and strings, arrays up to 8 dimensions, `CONST`, `OPTION EXPLICIT`, `#INCLUDE`.
- Graphics: `PIXEL`, `LINE`, `BOX`, `RBOX`, `CIRCLE`, `ARC`, `TRIANGLE`, `POLYGON`, `TEXT` in several fonts,
  `BLIT`, `SPRITE`, frame buffers (`FRAMEBUFFER`), `LOAD IMAGE`/`LOAD PNG`/`LOAD JPG`, `SAVE IMAGE`.
- Sound: `PLAY TONE`, `PLAY SOUND` (four channels, with noise), `PLAY WAV`, `PLAY FLAC`, `PLAY MP3`, `PLAY MODFILE`.
- Files on the SD card: `OPEN`, `INPUT #`, `PRINT #`, `FILES`, `CHDIR`, `MKDIR`, `COPY`, `RENAME`, `KILL`.
- `JSON$()`, `INKEY$`, `KEYDOWN()`, `ON KEY`, `SETTICK` timers, `DATE$`/`TIME$` (in the launcher's time zone).
- A full-screen editor with colours for the syntax: `EDIT "game.bas"`.

Many PicoCalc programs (and some for the PicoMite and the Colour Maximite) should run as they are, when they do not
use the pins or other hardware.

## Use

Start MMBasic from the launcher. Programs and settings live in `/sd/mmbasic` on the SD card (made the first time);
that is the current directory at start.

| Keys | What they do |
|---|---|
| Fn + Esc | Back to the launcher (also `QUIT`) |
| Ctrl + C | Stop the running program |
| Up, down at the prompt | Earlier commands |
| `EDIT "name.bas"` | Edit a program. In the editor: Esc leaves, Ctrl + Q saves and leaves, Ctrl + W saves and runs, Ctrl + R finds, Ctrl + T marks, Ctrl + Y pastes (or F1 to F5) |
| `RUN "name"` | Run a program (`.bas` may be left out) |
| `LIST`, `NEW`, `SAVE "name"` | As always |

A first program:

```basic
CLS
FOR i = 1 TO 12
  CIRCLE 160, 160, i * 12, 2, 1, RGB(i * 20, 255 - i * 20, 128)
NEXT
PLAY TONE 440, 660, 300
```

Speed: an empty `FOR` loop runs about 650 000 times a second, `a% = a% + i% * 2` about 110 000 times; whole
numbers (`%`, or `OPTION DEFAULT INTEGER`) are faster than floats, which the ESP32-P4 computes in software.

Not yet: USB gamepads (`DEVICE GAMEPAD`), serial ports (`OPEN "COM1:"`), `SYSTEM` (no shell) and the pins.

## How it is made

MMB4L talks to the computer through SDL2. `components/sdlshim` is the part of SDL2 that MMB4L uses, for the
badge:

- Windows: the panel shows the front window. The PPA scales MMBasic's own pixel buffer (ARGB8888) straight
  onto the panel (RGB565) and turns it with the screen; there is no copy in between.
- Keys: the BSP's scancodes become SDL key events, its characters SDL text events.
- Sound: a task asks MMBasic's mixer for blocks and writes them to I2S.
- Threads, mutexes and atomics are FreeRTOS. `SDL_GetTicks()` is the FreeRTOS tick count (the app runs at
  1000 Hz): MMB4L asks the time after every statement, and `esp_timer` cost a quarter of the time.

`components/mmb4l` compiles MMB4L from `mmb4l/` (the submodule, branch `why2025` of
[sebastius/mmb4l](https://github.com/sebastius/mmb4l)) with `why_compat.h`: ESP-IDF has no current directory,
`statvfs()`, symlinks or `exit()`, so that header gives them. MMB4L's own changes for the badge are small:
platform files `src/common/*_esp32.c`, the PicoCalc console as on Android, the large tables in PSRAM, and two
speed-ups (no lock for idle audio, no serial-port loop) after every statement.

Testing over the serial log (115200 baud): what is typed there goes to MMBasic. Ctrl + ] writes a screenshot to
the log (a `SHOT` block); Ctrl + ^ *text* Ctrl + _ types *text* as on the badge's own keyboard.

## Build

```sh
git submodule update --init apps/why-mmbasic/mmb4l
./build.sh            # build/why2025/application.bin
```

`MMB_PROFILE=1` with `idf.py -B build/prof ...` builds a local version with the
[tanmatsu-port-kit](../tanmatsu-port-kit) sampling profiler, which is GPL: never publish that build.
