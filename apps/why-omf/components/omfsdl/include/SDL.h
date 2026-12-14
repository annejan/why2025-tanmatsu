// The part of SDL2 that OpenOMF uses, on the WHY2025 badge: no windows, no renderer, no SDL audio.
// OpenOMF draws with its software renderer and mixes with its softmix backend; omfsdl.c shows and plays
// the results. Names and values as SDL 2 (zlib licence), so OpenOMF compiles unchanged.
//
// SPDX-License-Identifier: MIT
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
// As SDL_stdinc.h: OpenOMF counts on these through SDL.h.
#include <ctype.h>
#include <float.h>
#include <math.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <wchar.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef uint8_t  Uint8;
typedef int8_t   Sint8;
typedef uint16_t Uint16;
typedef int16_t  Sint16;
typedef uint32_t Uint32;
typedef int32_t  Sint32;
typedef uint64_t Uint64;
typedef int64_t  Sint64;
typedef enum { SDL_FALSE = 0, SDL_TRUE = 1 } SDL_bool;

#define SDLCALL
#define DECLSPEC
#define SDL_FORCE_INLINE static inline
#define SDL_COMPILE_TIME_ASSERT(name, x)
#define SDL_static_cast(type, expr) ((type)(expr))

#define SDL_MAJOR_VERSION 2
#define SDL_MINOR_VERSION 32
#define SDL_PATCHLEVEL    10
#define SDL_VERSIONNUM(X, Y, Z) ((X) * 1000 + (Y) * 100 + (Z))
#define SDL_COMPILEDVERSION SDL_VERSIONNUM(SDL_MAJOR_VERSION, SDL_MINOR_VERSION, SDL_PATCHLEVEL)
#define SDL_VERSION_ATLEAST(X, Y, Z) (SDL_COMPILEDVERSION >= SDL_VERSIONNUM(X, Y, Z))
typedef struct SDL_version { Uint8 major, minor, patch; } SDL_version;
#define SDL_VERSION(x) do { (x)->major = SDL_MAJOR_VERSION; (x)->minor = SDL_MINOR_VERSION; (x)->patch = SDL_PATCHLEVEL; } while (0)
void        SDL_GetVersion(SDL_version *ver);
const char *SDL_GetPlatform(void);

#include "SDL_scancode.h"
#include "SDL_keycode.h"

// ---- init, errors, time, memory
#define SDL_INIT_TIMER          0x00000001u
#define SDL_INIT_AUDIO          0x00000010u
#define SDL_INIT_VIDEO          0x00000020u
#define SDL_INIT_JOYSTICK       0x00000200u
#define SDL_INIT_HAPTIC         0x00001000u
#define SDL_INIT_GAMECONTROLLER 0x00002000u
#define SDL_INIT_EVENTS         0x00004000u
int         SDL_Init(Uint32 flags);
int         SDL_InitSubSystem(Uint32 flags);
void        SDL_QuitSubSystem(Uint32 flags);
Uint32      SDL_WasInit(Uint32 flags);
void        SDL_Quit(void);
const char *SDL_GetError(void);
void        SDL_Delay(Uint32 ms);
Uint32      SDL_GetTicks(void);
Uint64      SDL_GetTicks64(void);
void       *SDL_malloc(size_t size);
void        SDL_free(void *mem);
char       *SDL_GetBasePath(void);
char       *SDL_GetPrefPath(const char *org, const char *app);
int         SDL_ShowCursor(int toggle);
char       *SDL_GetClipboardText(void);
SDL_bool    SDL_HasClipboardText(void);
#define SDL_MESSAGEBOX_ERROR       0x10
#define SDL_MESSAGEBOX_WARNING     0x20
#define SDL_MESSAGEBOX_INFORMATION 0x40
typedef struct SDL_Window SDL_Window;
int SDL_ShowSimpleMessageBox(Uint32 flags, const char *title, const char *message, SDL_Window *window);

// ---- mutexes
typedef struct SDL_mutex SDL_mutex;
SDL_mutex *SDL_CreateMutex(void);
void       SDL_DestroyMutex(SDL_mutex *m);
int        SDL_LockMutex(SDL_mutex *m);
int        SDL_UnlockMutex(SDL_mutex *m);

// ---- files (only for writing net traces)
typedef struct SDL_RWops { FILE *f; } SDL_RWops;
SDL_RWops *SDL_RWFromFile(const char *file, const char *mode);
size_t     SDL_RWwrite(SDL_RWops *ctx, const void *ptr, size_t size, size_t num);
int        SDL_RWclose(SDL_RWops *ctx);

// ---- displays: the badge's panel only
typedef struct {
    Uint32 format;
    int    w, h, refresh_rate;
    void  *driverdata;
} SDL_DisplayMode;
int         SDL_GetNumVideoDisplays(void);
const char *SDL_GetDisplayName(int display);
int         SDL_GetNumDisplayModes(int display);
int         SDL_GetDisplayMode(int display, int index, SDL_DisplayMode *mode);

// ---- keyboard
typedef struct SDL_Keysym {
    SDL_Scancode scancode;
    SDL_Keycode  sym;
    Uint16       mod;
    Uint32       unused;
} SDL_Keysym;
const Uint8 *SDL_GetKeyboardState(int *numkeys);
SDL_Keymod   SDL_GetModState(void);
const char  *SDL_GetScancodeName(SDL_Scancode scancode);
SDL_Scancode SDL_GetScancodeFromName(const char *name);
void         SDL_StartTextInput(void);
void         SDL_StopTextInput(void);
SDL_bool     SDL_IsTextInputActive(void);

// ---- joysticks and game controllers: none (USB game pads: later)
typedef struct _SDL_Joystick       SDL_Joystick;
typedef struct _SDL_GameController SDL_GameController;
typedef struct _SDL_Haptic         SDL_Haptic;
typedef Sint32                     SDL_JoystickID;
typedef struct { Uint8 data[16]; } SDL_JoystickGUID;
#define SDL_JOYSTICK_AXIS_MAX 32767
#define SDL_JOYSTICK_AXIS_MIN -32768
typedef enum {
    SDL_CONTROLLER_AXIS_INVALID = -1,
    SDL_CONTROLLER_AXIS_LEFTX,
    SDL_CONTROLLER_AXIS_LEFTY,
    SDL_CONTROLLER_AXIS_RIGHTX,
    SDL_CONTROLLER_AXIS_RIGHTY,
    SDL_CONTROLLER_AXIS_TRIGGERLEFT,
    SDL_CONTROLLER_AXIS_TRIGGERRIGHT,
    SDL_CONTROLLER_AXIS_MAX
} SDL_GameControllerAxis;
typedef enum {
    SDL_CONTROLLER_BUTTON_INVALID = -1,
    SDL_CONTROLLER_BUTTON_A,
    SDL_CONTROLLER_BUTTON_B,
    SDL_CONTROLLER_BUTTON_X,
    SDL_CONTROLLER_BUTTON_Y,
    SDL_CONTROLLER_BUTTON_BACK,
    SDL_CONTROLLER_BUTTON_GUIDE,
    SDL_CONTROLLER_BUTTON_START,
    SDL_CONTROLLER_BUTTON_LEFTSTICK,
    SDL_CONTROLLER_BUTTON_RIGHTSTICK,
    SDL_CONTROLLER_BUTTON_LEFTSHOULDER,
    SDL_CONTROLLER_BUTTON_RIGHTSHOULDER,
    SDL_CONTROLLER_BUTTON_DPAD_UP,
    SDL_CONTROLLER_BUTTON_DPAD_DOWN,
    SDL_CONTROLLER_BUTTON_DPAD_LEFT,
    SDL_CONTROLLER_BUTTON_DPAD_RIGHT,
    SDL_CONTROLLER_BUTTON_MAX
} SDL_GameControllerButton;
int                 SDL_NumJoysticks(void);
SDL_Joystick       *SDL_JoystickOpen(int index);
void                SDL_JoystickClose(SDL_Joystick *j);
SDL_bool            SDL_JoystickGetAttached(SDL_Joystick *j);
SDL_JoystickID      SDL_JoystickInstanceID(SDL_Joystick *j);
const char         *SDL_JoystickNameForIndex(int index);
SDL_JoystickGUID    SDL_JoystickGetGUID(SDL_Joystick *j);
void                SDL_JoystickGetGUIDString(SDL_JoystickGUID guid, char *out, int len);
int                 SDL_JoystickNumAxes(SDL_Joystick *j);
int                 SDL_JoystickNumBalls(SDL_Joystick *j);
int                 SDL_JoystickNumButtons(SDL_Joystick *j);
int                 SDL_JoystickNumHats(SDL_Joystick *j);
SDL_bool            SDL_IsGameController(int index);
SDL_GameController *SDL_GameControllerOpen(int index);
void                SDL_GameControllerClose(SDL_GameController *c);
SDL_bool            SDL_GameControllerGetAttached(SDL_GameController *c);
SDL_Joystick       *SDL_GameControllerGetJoystick(SDL_GameController *c);
const char         *SDL_GameControllerNameForIndex(int index);
Uint8               SDL_GameControllerGetButton(SDL_GameController *c, SDL_GameControllerButton b);
Sint16              SDL_GameControllerGetAxis(SDL_GameController *c, SDL_GameControllerAxis a);
int                 SDL_GameControllerAddMappingsFromFile(const char *file);
int                 SDL_GameControllerNumMappings(void);
SDL_Haptic         *SDL_HapticOpenFromJoystick(SDL_Joystick *j);
void                SDL_HapticClose(SDL_Haptic *h);
int                 SDL_HapticRumbleSupported(SDL_Haptic *h);
int                 SDL_HapticRumbleInit(SDL_Haptic *h);
int                 SDL_HapticRumblePlay(SDL_Haptic *h, float strength, Uint32 length);

// ---- events
typedef enum {
    SDL_FIRSTEVENT = 0,
    SDL_QUIT = 0x100,
    SDL_WINDOWEVENT = 0x200,
    SDL_KEYDOWN = 0x300,
    SDL_KEYUP,
    SDL_TEXTEDITING,
    SDL_TEXTINPUT,
    SDL_MOUSEMOTION = 0x400,
    SDL_JOYDEVICEADDED = 0x605,
    SDL_JOYDEVICEREMOVED,
} SDL_EventType;
typedef enum {
    SDL_WINDOWEVENT_NONE,
    SDL_WINDOWEVENT_SHOWN,
    SDL_WINDOWEVENT_HIDDEN,
    SDL_WINDOWEVENT_EXPOSED,
    SDL_WINDOWEVENT_MOVED,
    SDL_WINDOWEVENT_RESIZED,
    SDL_WINDOWEVENT_SIZE_CHANGED,
    SDL_WINDOWEVENT_MINIMIZED,
    SDL_WINDOWEVENT_MAXIMIZED,
    SDL_WINDOWEVENT_RESTORED,
} SDL_WindowEventID;
#define SDL_PRESSED  1
#define SDL_RELEASED 0
typedef struct SDL_KeyboardEvent {
    Uint32     type, timestamp, windowID;
    Uint8      state, repeat, padding2, padding3;
    SDL_Keysym keysym;
} SDL_KeyboardEvent;
#define SDL_TEXTINPUTEVENT_TEXT_SIZE 32
typedef struct SDL_TextInputEvent {
    Uint32 type, timestamp, windowID;
    char   text[SDL_TEXTINPUTEVENT_TEXT_SIZE];
} SDL_TextInputEvent;
typedef struct SDL_WindowEvent {
    Uint32 type, timestamp, windowID;
    Uint8  event, padding1, padding2, padding3;
    Sint32 data1, data2;
} SDL_WindowEvent;
typedef struct SDL_JoyDeviceEvent {
    Uint32 type, timestamp;
    Sint32 which;
} SDL_JoyDeviceEvent;
typedef union SDL_Event {
    Uint32             type;
    SDL_KeyboardEvent  key;
    SDL_TextInputEvent text;
    SDL_WindowEvent    window;
    SDL_JoyDeviceEvent jdevice;
    Uint8              padding[56];
} SDL_Event;
int SDL_PollEvent(SDL_Event *event);

// ---- the badge
// Starts the panel, the keyboard and the speaker (or USB headphones).
bool omfsdl_badge_init(void);
// A 320x200 RGB565 picture to draw the next frame in, then show it (scaled to the panel, in the background).
uint16_t *omfsdl_frame_begin(void);
void      omfsdl_frame_end(void);
// Shows a 320x200 picture of 16-bit RGB565 pixels (copied).
void omfsdl_present_rgb565(const uint16_t *pixels, int w, int h);
// Plays sound: render(out, frames) fills 'frames' stereo 16-bit frames. NULL stops.
typedef void (*omfsdl_audio_render_fn)(int16_t *out, int frames);
bool omfsdl_audio_start(unsigned rate, omfsdl_audio_render_fn render);
void omfsdl_audio_stop(void);
// Testing: a key press or release as if typed on the badge (from the game's own task only).
void omfsdl_inject_key(SDL_Scancode s, bool down);
// Fn + Esc was pressed.
bool omfsdl_quit_requested(void);

#ifdef __cplusplus
}
#endif
