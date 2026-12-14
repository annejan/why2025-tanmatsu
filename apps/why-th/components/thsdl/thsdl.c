// SDL 2 stand-in for CorsixTH: events, timers, memory files, key names. The platform layer
// (thsdl_platform.h) brings input, time and audio. SPDX-License-Identifier: MIT
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>

#include "SDL.h"
#include "thsdl_platform.h"

// ---------------------------------------------------------------- basics

static char error_text[128] = "";

void SDL_GetVersion(SDL_version *ver) { SDL_VERSION(ver); }
int  SDL_Init(Uint32 flags) { (void)flags; return 0; }
void SDL_Quit(void) {}
const char *SDL_GetError(void) { return error_text; }

int SDL_SetError(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(error_text, sizeof(error_text), fmt, ap);
    va_end(ap);
    return -1;
}

void   SDL_Delay(Uint32 ms) { thsdl_platform_sleep(ms); }
Uint32 SDL_GetTicks(void) { return thsdl_platform_ticks(); }
Uint64 SDL_GetTicks64(void) { return thsdl_platform_ticks(); }
static volatile int cursor_shown = SDL_ENABLE;
int    SDL_ShowCursor(int toggle) {
    if (toggle == SDL_ENABLE || toggle == SDL_DISABLE) cursor_shown = toggle;
    return cursor_shown;
}
bool thsdl_cursor_shown(void) { return cursor_shown == SDL_ENABLE; }
void  *SDL_malloc(size_t size) { return malloc(size); }
void   SDL_free(void *mem) { free(mem); }

// ---------------------------------------------------------------- files

SDL_RWops *SDL_RWFromConstMem(const void *mem, int size) {
    SDL_RWops *rw = calloc(1, sizeof(*rw));
    if (!rw) return NULL;
    rw->base = mem;
    rw->size = size < 0 ? 0 : (size_t)size;
    return rw;
}

SDL_RWops *SDL_RWFromMem(void *mem, int size) { return SDL_RWFromConstMem(mem, size); }

SDL_RWops *SDL_RWFromFile(const char *file, const char *mode) {
    FILE *f = fopen(file, mode);
    if (!f) {
        SDL_SetError("Couldn't open %s", file);
        return NULL;
    }
    SDL_RWops *rw = calloc(1, sizeof(*rw));
    if (!rw) {
        fclose(f);
        return NULL;
    }
    rw->f = f;
    return rw;
}

size_t SDL_RWread(SDL_RWops *rw, void *ptr, size_t size, size_t maxnum) {
    if (!rw || size == 0) return 0;
    if (rw->f) return fread(ptr, size, maxnum, rw->f);
    size_t avail = (rw->size - rw->pos) / size;
    size_t n     = maxnum < avail ? maxnum : avail;
    memcpy(ptr, rw->base + rw->pos, n * size);
    rw->pos += n * size;
    return n;
}

Sint64 SDL_RWseek(SDL_RWops *rw, Sint64 offset, int whence) {
    if (!rw) return -1;
    if (rw->f) {
        if (fseek(rw->f, (long)offset, whence == RW_SEEK_SET ? SEEK_SET : whence == RW_SEEK_CUR ? SEEK_CUR : SEEK_END))
            return -1;
        return ftell(rw->f);
    }
    Sint64 base = whence == RW_SEEK_SET ? 0 : whence == RW_SEEK_CUR ? (Sint64)rw->pos : (Sint64)rw->size;
    Sint64 pos  = base + offset;
    if (pos < 0) pos = 0;
    if (pos > (Sint64)rw->size) pos = rw->size;
    rw->pos = (size_t)pos;
    return pos;
}

Sint64 SDL_RWtell(SDL_RWops *rw) { return SDL_RWseek(rw, 0, RW_SEEK_CUR); }

Sint64 SDL_RWsize(SDL_RWops *rw) {
    Sint64 here = SDL_RWtell(rw);
    Sint64 end  = SDL_RWseek(rw, 0, RW_SEEK_END);
    SDL_RWseek(rw, here, RW_SEEK_SET);
    return end;
}

int SDL_RWclose(SDL_RWops *rw) {
    if (!rw) return -1;
    if (rw->f) fclose(rw->f);
    free(rw);
    return 0;
}

// ---------------------------------------------------------------- threads: run at once

struct SDL_Thread {
    int status;
};

SDL_Thread *SDL_CreateThread(SDL_ThreadFunction fn, const char *name, void *data) {
    (void)name;
    SDL_Thread *t = calloc(1, sizeof(*t));
    if (!t) return NULL;
    t->status = fn(data);
    return t;
}

void SDL_WaitThread(SDL_Thread *t, int *status) {
    if (!t) return;
    if (status) *status = t->status;
    free(t);
}

// ---------------------------------------------------------------- events and timers

#define QUEUE_SIZE 256
static SDL_Event queue[QUEUE_SIZE];
static unsigned  queue_head, queue_tail;

// The platform may push from its own task: the queue is taken under thsdl_platform_event_lock().
int thsdl_push_event(const SDL_Event *e) {
    thsdl_platform_event_lock();
    unsigned last = (queue_tail + QUEUE_SIZE - 1) % QUEUE_SIZE;
    if (e->type == SDL_MOUSEMOTION && queue_head != queue_tail && queue[last].type == SDL_MOUSEMOTION) {
        // the game has not seen the last move yet: one move to the newest place
        queue[last].motion.x = e->motion.x;
        queue[last].motion.y = e->motion.y;
        queue[last].motion.xrel += e->motion.xrel;
        queue[last].motion.yrel += e->motion.yrel;
        queue[last].motion.timestamp = e->motion.timestamp;
        thsdl_platform_event_unlock();
        return 1;
    }
    unsigned next = (queue_tail + 1) % QUEUE_SIZE;
    int      ok   = next != queue_head;  // full: drop
    if (ok) {
        queue[queue_tail] = *e;
        queue_tail        = next;
    }
    thsdl_platform_event_unlock();
    return ok;
}

int SDL_PushEvent(SDL_Event *e) { return thsdl_push_event(e); }

#define MAX_TIMERS 64
static struct {
    SDL_TimerID       id;
    Uint32            interval;
    Uint32            due;
    SDL_TimerCallback callback;
    void             *param;
} timers[MAX_TIMERS];
static SDL_TimerID next_timer_id = 1;

SDL_TimerID SDL_AddTimer(Uint32 interval, SDL_TimerCallback callback, void *param) {
    for (int i = 0; i < MAX_TIMERS; i++) {
        if (timers[i].id == 0) {
            timers[i].id       = next_timer_id++;
            timers[i].interval = interval;
            timers[i].due      = SDL_GetTicks() + interval;
            timers[i].callback = callback;
            timers[i].param    = param;
            return timers[i].id;
        }
    }
    SDL_SetError("Too many timers");
    return 0;
}

SDL_bool SDL_RemoveTimer(SDL_TimerID id) {
    for (int i = 0; i < MAX_TIMERS; i++) {
        if (id && timers[i].id == id) {
            timers[i].id = 0;
            return SDL_TRUE;
        }
    }
    return SDL_FALSE;
}

static void run_timers(void) {
    Uint32 now = SDL_GetTicks();
    for (int i = 0; i < MAX_TIMERS; i++) {
        SDL_TimerID id = timers[i].id;
        if (id == 0 || (Sint32)(now - timers[i].due) < 0) continue;
        Uint32 next = timers[i].callback(timers[i].interval, timers[i].param);
        if (timers[i].id != id) continue;  // removed by its callback
        if (next == 0) {
            timers[i].id = 0;
        } else {
            timers[i].interval = next;
            timers[i].due += next;
            if ((Sint32)(now - timers[i].due) > (Sint32)(4 * next)) timers[i].due = now + next;  // fell behind
        }
    }
}

int SDL_PollEvent(SDL_Event *e) {
    if (queue_head == queue_tail) {
        thsdl_platform_poll();
        thsdl_mixer_poll();
        run_timers();
    }
    thsdl_platform_event_lock();
    int got = queue_head != queue_tail;
    if (got && e) {
        *e         = queue[queue_head];
        queue_head = (queue_head + 1) % QUEUE_SIZE;
    }
    thsdl_platform_event_unlock();
    return got;
}

int SDL_WaitEvent(SDL_Event *e) {
    while (!SDL_PollEvent(e)) thsdl_platform_sleep(1);
    return 1;
}

// ---------------------------------------------------------------- keyboard and mouse

static Uint16 mods;
static bool   key_state[SDL_NUM_SCANCODES];
static bool   text_input;
static int    mouse_x, mouse_y;

SDL_Keymod SDL_GetModState(void) { return (SDL_Keymod)mods; }
void       SDL_StartTextInput(void) { text_input = true; }
void       SDL_StopTextInput(void) { text_input = false; }
bool       thsdl_text_input_active(void) { return text_input; }

// The keycode SDL gives a scancode on a US layout.
static SDL_Keycode scancode_to_keycode(SDL_Scancode s) {
    if (s >= SDL_SCANCODE_A && s <= SDL_SCANCODE_Z) return 'a' + (s - SDL_SCANCODE_A);
    if (s >= SDL_SCANCODE_1 && s <= SDL_SCANCODE_9) return '1' + (s - SDL_SCANCODE_1);
    switch (s) {
        case SDL_SCANCODE_0: return '0';
        case SDL_SCANCODE_RETURN: return SDLK_RETURN;
        case SDL_SCANCODE_ESCAPE: return SDLK_ESCAPE;
        case SDL_SCANCODE_BACKSPACE: return SDLK_BACKSPACE;
        case SDL_SCANCODE_TAB: return SDLK_TAB;
        case SDL_SCANCODE_SPACE: return ' ';
        case SDL_SCANCODE_MINUS: return '-';
        case SDL_SCANCODE_EQUALS: return '=';
        case SDL_SCANCODE_LEFTBRACKET: return '[';
        case SDL_SCANCODE_RIGHTBRACKET: return ']';
        case SDL_SCANCODE_BACKSLASH: return '\\';
        case SDL_SCANCODE_SEMICOLON: return ';';
        case SDL_SCANCODE_APOSTROPHE: return '\'';
        case SDL_SCANCODE_GRAVE: return '`';
        case SDL_SCANCODE_COMMA: return ',';
        case SDL_SCANCODE_PERIOD: return '.';
        case SDL_SCANCODE_SLASH: return '/';
        case SDL_SCANCODE_DELETE: return SDLK_DELETE;
        default: return SDL_SCANCODE_TO_KEYCODE(s);
    }
}

static Uint16 modifier_of(SDL_Scancode s) {
    switch (s) {
        case SDL_SCANCODE_LSHIFT: return KMOD_LSHIFT;
        case SDL_SCANCODE_RSHIFT: return KMOD_RSHIFT;
        case SDL_SCANCODE_LCTRL: return KMOD_LCTRL;
        case SDL_SCANCODE_RCTRL: return KMOD_RCTRL;
        case SDL_SCANCODE_LALT: return KMOD_LALT;
        case SDL_SCANCODE_RALT: return KMOD_RALT;
        case SDL_SCANCODE_LGUI: return KMOD_LGUI;
        case SDL_SCANCODE_RGUI: return KMOD_RGUI;
        default: return 0;
    }
}

void thsdl_push_key(SDL_Scancode s, bool down) {
    if (s <= SDL_SCANCODE_UNKNOWN || s >= SDL_NUM_SCANCODES) return;
    Uint16 m = modifier_of(s);
    if (m) mods = down ? (mods | m) : (mods & ~m);
    SDL_Event e         = {0};
    e.key.type          = down ? SDL_KEYDOWN : SDL_KEYUP;
    e.key.timestamp     = SDL_GetTicks();
    e.key.state         = down ? SDL_PRESSED : SDL_RELEASED;
    e.key.repeat        = down && key_state[s];
    e.key.keysym.scancode = s;
    e.key.keysym.sym    = scancode_to_keycode(s);
    e.key.keysym.mod    = mods;
    key_state[s]        = down;
    thsdl_push_event(&e);
}

void thsdl_push_text(const char *utf8) {
    if (!text_input || !utf8 || !utf8[0]) return;
    SDL_Event e = {0};
    e.text.type = SDL_TEXTINPUT;
    e.text.timestamp = SDL_GetTicks();
    snprintf(e.text.text, sizeof(e.text.text), "%s", utf8);
    thsdl_push_event(&e);
}

void thsdl_push_mouse_motion(int x, int y, int xrel, int yrel) {
    mouse_x       = x;
    mouse_y       = y;
    SDL_Event e   = {0};
    e.motion.type = SDL_MOUSEMOTION;
    e.motion.timestamp = SDL_GetTicks();
    e.motion.x    = x;
    e.motion.y    = y;
    e.motion.xrel = xrel;
    e.motion.yrel = yrel;
    thsdl_push_event(&e);
}

void thsdl_push_mouse_button(int button, bool down, int x, int y) {
    SDL_Event e     = {0};
    e.button.type   = down ? SDL_MOUSEBUTTONDOWN : SDL_MOUSEBUTTONUP;
    e.button.timestamp = SDL_GetTicks();
    e.button.button = (Uint8)button;
    e.button.state  = down ? SDL_PRESSED : SDL_RELEASED;
    e.button.clicks = 1;
    e.button.x      = x;
    e.button.y      = y;
    thsdl_push_event(&e);
}

void thsdl_push_mouse_wheel(int x, int y) {
    SDL_Event e  = {0};
    e.wheel.type = SDL_MOUSEWHEEL;
    e.wheel.timestamp = SDL_GetTicks();
    e.wheel.x    = x;
    e.wheel.y    = y;
    thsdl_push_event(&e);
}

void thsdl_mouse_position(int *x, int *y) {
    *x = mouse_x;
    *y = mouse_y;
}

// SDL's names (SDL_keyboard.c) for the keys of a PC keyboard: CorsixTH binds its hotkeys by name.
static const struct {
    SDL_Scancode code;
    const char  *name;
} key_names[] = {
    {SDL_SCANCODE_RETURN, "Return"},        {SDL_SCANCODE_ESCAPE, "Escape"},
    {SDL_SCANCODE_BACKSPACE, "Backspace"},  {SDL_SCANCODE_TAB, "Tab"},
    {SDL_SCANCODE_SPACE, "Space"},          {SDL_SCANCODE_CAPSLOCK, "CapsLock"},
    {SDL_SCANCODE_PRINTSCREEN, "PrintScreen"}, {SDL_SCANCODE_SCROLLLOCK, "ScrollLock"},
    {SDL_SCANCODE_PAUSE, "Pause"},          {SDL_SCANCODE_INSERT, "Insert"},
    {SDL_SCANCODE_HOME, "Home"},            {SDL_SCANCODE_PAGEUP, "PageUp"},
    {SDL_SCANCODE_DELETE, "Delete"},        {SDL_SCANCODE_END, "End"},
    {SDL_SCANCODE_PAGEDOWN, "PageDown"},    {SDL_SCANCODE_RIGHT, "Right"},
    {SDL_SCANCODE_LEFT, "Left"},            {SDL_SCANCODE_DOWN, "Down"},
    {SDL_SCANCODE_UP, "Up"},                {SDL_SCANCODE_NUMLOCKCLEAR, "Numlock"},
    {SDL_SCANCODE_KP_DIVIDE, "Keypad /"},   {SDL_SCANCODE_KP_MULTIPLY, "Keypad *"},
    {SDL_SCANCODE_KP_MINUS, "Keypad -"},    {SDL_SCANCODE_KP_PLUS, "Keypad +"},
    {SDL_SCANCODE_KP_ENTER, "Keypad Enter"}, {SDL_SCANCODE_KP_PERIOD, "Keypad ."},
    {SDL_SCANCODE_LCTRL, "Left Ctrl"},      {SDL_SCANCODE_LSHIFT, "Left Shift"},
    {SDL_SCANCODE_LALT, "Left Alt"},        {SDL_SCANCODE_LGUI, "Left GUI"},
    {SDL_SCANCODE_RCTRL, "Right Ctrl"},     {SDL_SCANCODE_RSHIFT, "Right Shift"},
    {SDL_SCANCODE_RALT, "Right Alt"},       {SDL_SCANCODE_RGUI, "Right GUI"},
    {SDL_SCANCODE_APPLICATION, "Application"},
};

const char *SDL_GetScancodeName(SDL_Scancode s) {
    static char buf[16];
    if (s >= SDL_SCANCODE_A && s <= SDL_SCANCODE_Z) {
        snprintf(buf, sizeof(buf), "%c", 'A' + (s - SDL_SCANCODE_A));
        return buf;
    }
    if (s >= SDL_SCANCODE_1 && s <= SDL_SCANCODE_0) {
        snprintf(buf, sizeof(buf), "%c", s == SDL_SCANCODE_0 ? '0' : '1' + (s - SDL_SCANCODE_1));
        return buf;
    }
    if (s >= SDL_SCANCODE_F1 && s <= SDL_SCANCODE_F12) {
        snprintf(buf, sizeof(buf), "F%d", 1 + (s - SDL_SCANCODE_F1));
        return buf;
    }
    if (s >= SDL_SCANCODE_KP_1 && s <= SDL_SCANCODE_KP_0) {
        snprintf(buf, sizeof(buf), "Keypad %d", s == SDL_SCANCODE_KP_0 ? 0 : 1 + (s - SDL_SCANCODE_KP_1));
        return buf;
    }
    for (size_t i = 0; i < sizeof(key_names) / sizeof(key_names[0]); i++) {
        if (key_names[i].code == s) return key_names[i].name;
    }
    return "";
}

const char *SDL_GetKeyName(SDL_Keycode key) {
    static char buf[8];
    switch (key) {
        case SDLK_RETURN: return "Return";
        case SDLK_ESCAPE: return "Escape";
        case SDLK_BACKSPACE: return "Backspace";
        case SDLK_TAB: return "Tab";
        case SDLK_SPACE: return "Space";
        case SDLK_DELETE: return "Delete";
        default: break;
    }
    if (key & SDLK_SCANCODE_MASK) return SDL_GetScancodeName((SDL_Scancode)(key & ~SDLK_SCANCODE_MASK));
    if (key >= 'a' && key <= 'z') key -= 32;
    if (key > 0 && key < 128) {
        buf[0] = (char)key;
        buf[1] = 0;
        return buf;
    }
    return "";
}
