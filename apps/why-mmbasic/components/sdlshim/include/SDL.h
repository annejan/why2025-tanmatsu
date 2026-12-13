// The part of SDL2 that MMB4L uses, on the WHY2025 badge (ESP32-P4, ESP-IDF).
// Windows: the panel shows the front window, scaled and centred by the PPA.
// Events: the BSP's keyboard. Audio: a task that pulls the callback into I2S.
// Threads, mutexes and atomics: FreeRTOS. Game controllers: none yet.
//
// SPDX-License-Identifier: MIT
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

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

#include "SDL_scancode.h"
#include "SDL_keycode.h"

// --- Init, errors, time ---
#define SDL_INIT_TIMER          0x00000001u
#define SDL_INIT_AUDIO          0x00000010u
#define SDL_INIT_VIDEO          0x00000020u
#define SDL_INIT_JOYSTICK       0x00000200u
#define SDL_INIT_GAMECONTROLLER 0x00002000u
#define SDL_INIT_EVENTS         0x00004000u
int         SDL_Init(Uint32 flags);
void        SDL_Quit(void);
const char *SDL_GetError(void);
void        SDL_Delay(Uint32 ms);
Uint32      SDL_GetTicks(void);
Uint64      SDL_GetTicks64(void);

// --- Atomics, mutexes, threads ---
typedef struct { int value; } SDL_atomic_t;
static inline int SDL_AtomicGet(SDL_atomic_t *a) { return __atomic_load_n(&a->value, __ATOMIC_SEQ_CST); }
static inline int SDL_AtomicSet(SDL_atomic_t *a, int v) { return __atomic_exchange_n(&a->value, v, __ATOMIC_SEQ_CST); }
typedef struct SDL_mutex SDL_mutex;
SDL_mutex *SDL_CreateMutex(void);
void       SDL_DestroyMutex(SDL_mutex *m);
int        SDL_LockMutex(SDL_mutex *m);
int        SDL_UnlockMutex(SDL_mutex *m);
typedef struct SDL_Thread SDL_Thread;
typedef int (*SDL_ThreadFunction)(void *data);
SDL_Thread *SDL_CreateThread(SDL_ThreadFunction fn, const char *name, void *data);

// --- Video ---
typedef struct SDL_Rect { int x, y, w, h; } SDL_Rect;
typedef struct SDL_Window   SDL_Window;
typedef struct SDL_Renderer SDL_Renderer;
typedef struct SDL_Texture  SDL_Texture;
typedef void               *SDL_GLContext;
typedef enum {
    SDL_WINDOW_FULLSCREEN    = 0x00000001,
    SDL_WINDOW_OPENGL        = 0x00000002,
    SDL_WINDOW_SHOWN         = 0x00000004,
    SDL_WINDOW_HIDDEN        = 0x00000008,
    SDL_WINDOW_INPUT_FOCUS   = 0x00000200,
} SDL_WindowFlags;
#define SDL_WINDOWPOS_UNDEFINED 0x1FFF0000u
#define SDL_WINDOWPOS_CENTERED  0x2FFF0000u
typedef struct {
    Uint32 format;
    int    w, h, refresh_rate;
    void  *driverdata;
} SDL_DisplayMode;
typedef enum { SDL_BLENDMODE_NONE = 0, SDL_BLENDMODE_BLEND = 1 } SDL_BlendMode;
#define SDL_ALPHA_OPAQUE 255
#define SDL_ALPHA_TRANSPARENT 0
#define SDL_RENDERER_ACCELERATED  0x00000002
#define SDL_RENDER_PRESENTVSYNC   0x00000004
#define SDL_PIXELFORMAT_ARGB8888  0x16362004u
#define SDL_TEXTUREACCESS_STREAMING 1

int          SDL_GetCurrentDisplayMode(int display, SDL_DisplayMode *mode);
SDL_Window  *SDL_CreateWindow(const char *title, int x, int y, int w, int h, Uint32 flags);
void         SDL_DestroyWindow(SDL_Window *w);
Uint32       SDL_GetWindowID(SDL_Window *w);
Uint32       SDL_GetWindowFlags(SDL_Window *w);
void         SDL_ShowWindow(SDL_Window *w);
void         SDL_RaiseWindow(SDL_Window *w);
void         SDL_SetWindowTitle(SDL_Window *w, const char *title);
SDL_Renderer *SDL_CreateRenderer(SDL_Window *w, int index, Uint32 flags);
void         SDL_DestroyRenderer(SDL_Renderer *r);
int          SDL_SetRenderDrawColor(SDL_Renderer *r, Uint8 red, Uint8 green, Uint8 blue, Uint8 a);
int          SDL_SetRenderDrawBlendMode(SDL_Renderer *r, SDL_BlendMode mode);
int          SDL_RenderClear(SDL_Renderer *r);
int          SDL_RenderCopy(SDL_Renderer *r, SDL_Texture *t, const SDL_Rect *src, const SDL_Rect *dst);
void         SDL_RenderPresent(SDL_Renderer *r);
SDL_Texture *SDL_CreateTexture(SDL_Renderer *r, Uint32 format, int access, int w, int h);
void         SDL_DestroyTexture(SDL_Texture *t);
int          SDL_UpdateTexture(SDL_Texture *t, const SDL_Rect *rect, const void *pixels, int pitch);
int          SDL_LockTexture(SDL_Texture *t, const SDL_Rect *rect, void **pixels, int *pitch);
void         SDL_UnlockTexture(SDL_Texture *t);
int          SDL_SetTextureBlendMode(SDL_Texture *t, SDL_BlendMode mode);

// --- Keyboard ---
typedef struct SDL_Keysym {
    SDL_Scancode scancode;
    SDL_Keycode  sym;
    Uint16       mod;
    Uint32       unused;
} SDL_Keysym;
SDL_Keymod  SDL_GetModState(void);
const char *SDL_GetKeyName(SDL_Keycode key);
void        SDL_StartTextInput(void);

// --- Game controllers (none on the badge yet) ---
typedef struct _SDL_Joystick       SDL_Joystick;
typedef struct _SDL_GameController SDL_GameController;
typedef Sint32                     SDL_JoystickID;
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
#define SDL_QUERY   -1
#define SDL_IGNORE   0
#define SDL_DISABLE  0
#define SDL_ENABLE   1
int                 SDL_NumJoysticks(void);
SDL_Joystick       *SDL_JoystickOpen(int index);
void                SDL_JoystickClose(SDL_Joystick *j);
SDL_JoystickID      SDL_JoystickInstanceID(SDL_Joystick *j);
int                 SDL_GameControllerEventState(int state);
SDL_GameController *SDL_GameControllerOpen(int index);
void                SDL_GameControllerClose(SDL_GameController *c);
char               *SDL_GameControllerMapping(SDL_GameController *c);
Uint8               SDL_GameControllerGetButton(SDL_GameController *c, SDL_GameControllerButton b);
Sint16              SDL_GameControllerGetAxis(SDL_GameController *c, SDL_GameControllerAxis a);
SDL_bool            SDL_GameControllerHasRumble(SDL_GameController *c);
SDL_bool            SDL_GameControllerHasRumbleTriggers(SDL_GameController *c);
int SDL_GameControllerRumble(SDL_GameController *c, Uint16 lo, Uint16 hi, Uint32 ms);
int SDL_GameControllerRumbleTriggers(SDL_GameController *c, Uint16 l, Uint16 r, Uint32 ms);
int SDL_GameControllerSetLED(SDL_GameController *c, Uint8 r, Uint8 g, Uint8 b);
void SDL_free(void *mem);

// --- Events ---
typedef enum {
    SDL_FIRSTEVENT = 0,
    SDL_QUIT = 0x100,
    SDL_WINDOWEVENT = 0x200,
    SDL_KEYDOWN = 0x300,
    SDL_KEYUP,
    SDL_TEXTEDITING,
    SDL_TEXTINPUT,
    SDL_CONTROLLERAXISMOTION = 0x650,
    SDL_CONTROLLERBUTTONDOWN,
    SDL_CONTROLLERBUTTONUP,
    SDL_CONTROLLERDEVICEADDED,
    SDL_CONTROLLERDEVICEREMOVED,
    SDL_FINGERDOWN = 0x700,
    SDL_FINGERUP,
    SDL_FINGERMOTION,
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
    SDL_WINDOWEVENT_ENTER,
    SDL_WINDOWEVENT_LEAVE,
    SDL_WINDOWEVENT_FOCUS_GAINED,
    SDL_WINDOWEVENT_FOCUS_LOST,
    SDL_WINDOWEVENT_CLOSE,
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
typedef struct SDL_ControllerAxisEvent {
    Uint32         type, timestamp;
    SDL_JoystickID which;
    Uint8          axis, padding1, padding2, padding3;
    Sint16         value;
    Uint16         padding4;
} SDL_ControllerAxisEvent;
typedef struct SDL_ControllerButtonEvent {
    Uint32         type, timestamp;
    SDL_JoystickID which;
    Uint8          button, state, padding1, padding2;
} SDL_ControllerButtonEvent;
typedef struct SDL_ControllerDeviceEvent {
    Uint32 type, timestamp;
    Sint32 which;
} SDL_ControllerDeviceEvent;
typedef struct SDL_TouchFingerEvent {
    Uint32 type, timestamp;
    Sint64 touchId, fingerId;
    float  x, y, dx, dy, pressure;
    Uint32 windowID;
} SDL_TouchFingerEvent;
typedef union SDL_Event {
    Uint32                    type;
    SDL_KeyboardEvent         key;
    SDL_TextInputEvent        text;
    SDL_WindowEvent           window;
    SDL_ControllerAxisEvent   caxis;
    SDL_ControllerButtonEvent cbutton;
    SDL_ControllerDeviceEvent cdevice;
    SDL_TouchFingerEvent      tfinger;
    Uint8                     padding[56];
} SDL_Event;
typedef int (*SDL_EventFilter)(void *userdata, SDL_Event *event);
int  SDL_PollEvent(SDL_Event *event);
void SDL_FilterEvents(SDL_EventFilter filter, void *userdata);

// --- Audio ---
typedef Uint16 SDL_AudioFormat;
#define AUDIO_S16LSB 0x8010
#define AUDIO_S16    AUDIO_S16LSB
#define AUDIO_F32LSB 0x8120
#define AUDIO_F32    AUDIO_F32LSB
typedef void (*SDL_AudioCallback)(void *userdata, Uint8 *stream, int len);
typedef struct SDL_AudioSpec {
    int               freq;
    SDL_AudioFormat   format;
    Uint8             channels;
    Uint8             silence;
    Uint16            samples;
    Uint16            padding;
    Uint32            size;
    SDL_AudioCallback callback;
    void             *userdata;
} SDL_AudioSpec;
int  SDL_OpenAudio(SDL_AudioSpec *desired, SDL_AudioSpec *obtained);
void SDL_CloseAudio(void);
void SDL_PauseAudio(int pause_on);
void SDL_LockAudio(void);
void SDL_UnlockAudio(void);

// --- Badge extras (not SDL) ---
// Shows 'pixels' (ARGB8888, w x h) in the renderer's window without a copy: the PPA reads them
// while the program goes on (it may tear, it never stalls). They must stay valid until
// SDL_DestroyRenderer().
void SDL_ESP_PresentPixels(SDL_Renderer *r, const uint32_t *pixels, int w, int h);
// Starts the display and input; call once before anything else.
bool sdlshim_badge_init(void);
// True once the user asked to leave (Fn + Esc); the app then returns to the launcher.
bool sdlshim_quit_requested(void);
// Testing: the panel's picture on the log as a SHOT block.
void sdlshim_debug_shot(const char *name);
// Testing: 'text' typed on the badge's keyboard, through the BSP's input queue.
void sdlshim_debug_type(const char *text);

#ifdef __cplusplus
}
#endif
