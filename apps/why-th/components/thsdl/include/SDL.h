// The part of SDL 2 and SDL_mixer that CorsixTH uses, for platforms without SDL (the WHY2025 badge).
// CorsixTH draws with its software renderer (th_gfx_soft); thsdl.c has the events, timers and files,
// thsdl_mixer.c the sound. A platform (badge or host) supplies input, the screen and the audio output
// through thsdl_platform.h. Names and values as SDL 2 (zlib licence), so CorsixTH compiles unchanged.
//
// SPDX-License-Identifier: MIT
#pragma once
#include "SDL_stdinc.h"

#ifdef __cplusplus
extern "C" {
#endif

#define SDL_MAJOR_VERSION 2
#define SDL_MINOR_VERSION 32
#define SDL_PATCHLEVEL    10
#define SDL_VERSIONNUM(X, Y, Z) ((X) * 1000 + (Y) * 100 + (Z))
#define SDL_COMPILEDVERSION SDL_VERSIONNUM(SDL_MAJOR_VERSION, SDL_MINOR_VERSION, SDL_PATCHLEVEL)
#define SDL_VERSION_ATLEAST(X, Y, Z) (SDL_COMPILEDVERSION >= SDL_VERSIONNUM(X, Y, Z))
typedef struct SDL_version { Uint8 major, minor, patch; } SDL_version;
#define SDL_VERSION(x) do { (x)->major = SDL_MAJOR_VERSION; (x)->minor = SDL_MINOR_VERSION; (x)->patch = SDL_PATCHLEVEL; } while (0)
void SDL_GetVersion(SDL_version *ver);

#include "SDL_scancode.h"
#include "SDL_keycode.h"

// ---- init, errors, time
#define SDL_INIT_TIMER      0x00000001u
#define SDL_INIT_AUDIO      0x00000010u
#define SDL_INIT_VIDEO      0x00000020u
#define SDL_INIT_EVENTS     0x00004000u
#define SDL_INIT_EVERYTHING 0x0000F231u
int         SDL_Init(Uint32 flags);
void        SDL_Quit(void);
const char *SDL_GetError(void);
int         SDL_SetError(const char *fmt, ...);
void        SDL_Delay(Uint32 ms);
Uint32      SDL_GetTicks(void);
Uint64      SDL_GetTicks64(void);
int         SDL_ShowCursor(int toggle);
#define SDL_ENABLE  1
#define SDL_DISABLE 0
#define SDL_QUERY   -1
void       *SDL_malloc(size_t size);
void        SDL_free(void *mem);

// ---- rectangles
typedef struct SDL_Point { int x, y; } SDL_Point;
typedef struct SDL_Rect { int x, y, w, h; } SDL_Rect;
typedef struct SDL_FRect { float x, y, w, h; } SDL_FRect;
static inline SDL_bool SDL_RectEmpty(const SDL_Rect *r) { return (!r || r->w <= 0 || r->h <= 0) ? SDL_TRUE : SDL_FALSE; }

// ---- video: no windows or renderer; th_gfx_soft draws the frames
typedef struct SDL_Window   SDL_Window;
typedef struct SDL_Renderer SDL_Renderer;
typedef struct SDL_Texture  SDL_Texture;  // th_gfx_soft's image
void SDL_DestroyTexture(SDL_Texture *texture);
#define SDL_PIXELFORMAT_RGB24       0x17101803u
#define SDL_TEXTUREACCESS_STREAMING 1

// ---- files in memory
#define RW_SEEK_SET 0
#define RW_SEEK_CUR 1
#define RW_SEEK_END 2
typedef struct SDL_RWops {
    const Uint8 *base;  // memory
    size_t       size;
    size_t       pos;
    FILE        *f;     // or a file
} SDL_RWops;
SDL_RWops *SDL_RWFromConstMem(const void *mem, int size);
SDL_RWops *SDL_RWFromMem(void *mem, int size);
SDL_RWops *SDL_RWFromFile(const char *file, const char *mode);
size_t     SDL_RWread(SDL_RWops *ctx, void *ptr, size_t size, size_t maxnum);
Sint64     SDL_RWseek(SDL_RWops *ctx, Sint64 offset, int whence);
Sint64     SDL_RWtell(SDL_RWops *ctx);
Sint64     SDL_RWsize(SDL_RWops *ctx);
int        SDL_RWclose(SDL_RWops *ctx);

// ---- threads: run at once (only music loading uses one)
typedef struct SDL_Thread SDL_Thread;
typedef int (*SDL_ThreadFunction)(void *data);
SDL_Thread *SDL_CreateThread(SDL_ThreadFunction fn, const char *name, void *data);
void        SDL_WaitThread(SDL_Thread *thread, int *status);

// ---- timers: called from the event loop
typedef int SDL_TimerID;
typedef Uint32 (*SDL_TimerCallback)(Uint32 interval, void *param);
SDL_TimerID SDL_AddTimer(Uint32 interval, SDL_TimerCallback callback, void *param);
SDL_bool    SDL_RemoveTimer(SDL_TimerID id);

// ---- keyboard and mouse
typedef struct SDL_Keysym {
    SDL_Scancode scancode;
    SDL_Keycode  sym;
    Uint16       mod;
    Uint32       unused;
} SDL_Keysym;
SDL_Keymod   SDL_GetModState(void);
const char  *SDL_GetKeyName(SDL_Keycode key);
const char  *SDL_GetScancodeName(SDL_Scancode scancode);
void         SDL_StartTextInput(void);
void         SDL_StopTextInput(void);
#define SDL_BUTTON_LEFT   1
#define SDL_BUTTON_MIDDLE 2
#define SDL_BUTTON_RIGHT  3
#define SDL_RELEASED 0
#define SDL_PRESSED  1

// ---- events
typedef enum {
    SDL_FIRSTEVENT = 0,
    SDL_QUIT = 0x100,
    SDL_WINDOWEVENT = 0x200,
    SDL_SYSWMEVENT,
    SDL_KEYDOWN = 0x300,
    SDL_KEYUP,
    SDL_TEXTEDITING,
    SDL_TEXTINPUT,
    SDL_MOUSEMOTION = 0x400,
    SDL_MOUSEBUTTONDOWN,
    SDL_MOUSEBUTTONUP,
    SDL_MOUSEWHEEL,
    SDL_MULTIGESTURE = 0x802,
    SDL_USEREVENT = 0x8000,
    SDL_LASTEVENT = 0xFFFF
} SDL_EventType;
enum {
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
};
typedef struct { Uint32 type, timestamp, windowID; Uint8 state, repeat, padding2, padding3; SDL_Keysym keysym; } SDL_KeyboardEvent;
#define SDL_TEXTINPUTEVENT_TEXT_SIZE 32
typedef struct { Uint32 type, timestamp, windowID; char text[SDL_TEXTINPUTEVENT_TEXT_SIZE]; } SDL_TextInputEvent;
typedef struct { Uint32 type, timestamp, windowID; char text[32]; Sint32 start, length; } SDL_TextEditingEvent;
typedef struct { Uint32 type, timestamp, windowID, which, state; Sint32 x, y, xrel, yrel; } SDL_MouseMotionEvent;
typedef struct { Uint32 type, timestamp, windowID, which; Uint8 button, state, clicks, padding1; Sint32 x, y; } SDL_MouseButtonEvent;
typedef struct { Uint32 type, timestamp, windowID, which; Sint32 x, y; Uint32 direction; } SDL_MouseWheelEvent;
typedef struct { Uint32 type, timestamp; Sint64 touchId; float dTheta, dDist, x, y; Uint16 numFingers, padding; } SDL_MultiGestureEvent;
typedef struct { Uint32 type, timestamp, windowID; Uint8 event, padding1, padding2, padding3; Sint32 data1, data2; } SDL_WindowEvent;
typedef struct { Uint32 type, timestamp, windowID; Sint32 code; void *data1, *data2; } SDL_UserEvent;
typedef union SDL_Event {
    Uint32                type;
    SDL_KeyboardEvent     key;
    SDL_TextInputEvent    text;
    SDL_TextEditingEvent  edit;
    SDL_MouseMotionEvent  motion;
    SDL_MouseButtonEvent  button;
    SDL_MouseWheelEvent   wheel;
    SDL_MultiGestureEvent mgesture;
    SDL_WindowEvent       window;
    SDL_UserEvent         user;
    Uint8                 padding[56];
} SDL_Event;
int SDL_PushEvent(SDL_Event *event);
int SDL_PollEvent(SDL_Event *event);
int SDL_WaitEvent(SDL_Event *event);

// ---- window manager bits CorsixTH asks for (Windows only there)
typedef struct SDL_SysWMinfo { SDL_version version; } SDL_SysWMinfo;
static inline SDL_bool SDL_GetWindowWMInfo(SDL_Window *w, SDL_SysWMinfo *i) { (void)w; (void)i; return SDL_FALSE; }

#ifdef __cplusplus
}
#endif
