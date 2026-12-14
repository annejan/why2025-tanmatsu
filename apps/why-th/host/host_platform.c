// Host platform for testing the badge port on a PC without a window: frames go to PPM files, input
// comes from a script, sound goes to a WAV file. SPDX-License-Identifier: MIT
//
// TH_SCRIPT  file with lines "<ms> <command> [args]":
//              key <name>         press and release a key (SDL name: Escape, Return, A, F1, Left ...)
//              down <name> / up <name>
//              move <x> <y>       mouse to game pixel x, y
//              click <x> <y> [b]  move there and click (button 1 left, 3 right)
//              text <string>      typed text
//              shot <name>        save the next frame as <name>.ppm
//              quit
// TH_OUT     folder for the frames and sound.wav (default: .)
// TH_SHOTS   save a frame every this many ms (default: none)
#define _GNU_SOURCE
#include <malloc.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>
#include <unistd.h>

#include "thsdl_platform.h"

extern size_t th_soft_image_bytes;

// The game's Lua state, with an allocator that counts (linked with --wrap=luaL_newstate).
#include "lauxlib.h"
#include "lua.h"
static size_t lua_bytes, lua_peak;
static void  *counting_alloc(void *ud, void *ptr, size_t osize, size_t nsize) {
    (void)ud;
    if (ptr) lua_bytes -= osize;
    if (nsize == 0) {
        free(ptr);
        return NULL;
    }
    void *p = realloc(ptr, nsize);
    if (p) lua_bytes += nsize;
    else if (ptr) lua_bytes += osize;
    if (lua_bytes > lua_peak) lua_peak = lua_bytes;
    return p;
}
lua_State *__wrap_luaL_newstate(void) {
    lua_State  *L  = lua_newstate(counting_alloc, NULL);
    const char *gc = getenv("TH_GC");  // "gen", or "inc:<pause>:<stepmul>"
    if (L && gc && !strcmp(gc, "gen")) lua_gc(L, LUA_GCGEN, 0, 0);
    int pause = 0, stepmul = 0;
    if (L && gc && sscanf(gc, "inc:%d:%d", &pause, &stepmul) == 2) lua_gc(L, LUA_GCINC, pause, stepmul, 0);
    return L;
}
static struct timespec start;
static const char     *out_dir = ".";

uint32_t thsdl_platform_ticks(void) {
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    if (start.tv_sec == 0 && start.tv_nsec == 0) start = now;
    return (uint32_t)((now.tv_sec - start.tv_sec) * 1000 + (now.tv_nsec - start.tv_nsec) / 1000000);
}

void thsdl_platform_sleep(uint32_t ms) { usleep(ms * 1000); }

// ---------------------------------------------------------------- script

typedef struct {
    uint32_t at;
    char     cmd[16];
    char     arg[96];
} step_t;
static step_t *steps;
static int     step_count, step_next;
static char    shot_name[96];
static int     mouse_x, mouse_y;

static void load_script(void) {
    const char *path = getenv("TH_SCRIPT");
    if (!path) return;
    FILE *f = fopen(path, "r");
    if (!f) {
        fprintf(stderr, "host: no script %s\n", path);
        return;
    }
    char line[160];
    while (fgets(line, sizeof(line), f)) {
        step_t s = {0};
        int    n = 0;
        if (line[0] == '#' || sscanf(line, "%u %15s %n", &s.at, s.cmd, &n) < 2) continue;
        snprintf(s.arg, sizeof(s.arg), "%s", line + n);
        s.arg[strcspn(s.arg, "\r\n")] = 0;
        steps = realloc(steps, sizeof(step_t) * (step_count + 1));
        steps[step_count++] = s;
    }
    fclose(f);
}

static SDL_Scancode scancode_named(const char *name) {
    for (int s = 1; s < SDL_NUM_SCANCODES; s++) {
        const char *n = SDL_GetScancodeName((SDL_Scancode)s);
        if (n[0] && strcasecmp(n, name) == 0) return (SDL_Scancode)s;
    }
    fprintf(stderr, "host: unknown key %s\n", name);
    return SDL_SCANCODE_UNKNOWN;
}

static void run_step(const step_t *s) {
    fprintf(stderr, "host: %u %s %s\n", s->at, s->cmd, s->arg);
    if (!strcmp(s->cmd, "key") || !strcmp(s->cmd, "down")) {
        thsdl_push_key(scancode_named(s->arg), true);
        if (!strcmp(s->cmd, "key")) thsdl_push_key(scancode_named(s->arg), false);
    } else if (!strcmp(s->cmd, "up")) {
        thsdl_push_key(scancode_named(s->arg), false);
    } else if (!strcmp(s->cmd, "move") || !strcmp(s->cmd, "click")) {
        int x = 0, y = 0, b = 1;
        sscanf(s->arg, "%d %d %d", &x, &y, &b);
        thsdl_push_mouse_motion(x, y, x - mouse_x, y - mouse_y);
        mouse_x = x;
        mouse_y = y;
        if (!strcmp(s->cmd, "click")) {
            thsdl_push_mouse_button(b, true, x, y);
            thsdl_push_mouse_button(b, false, x, y);
        }
    } else if (!strcmp(s->cmd, "text")) {
        thsdl_push_text(s->arg);
    } else if (!strcmp(s->cmd, "shot")) {
        snprintf(shot_name, sizeof(shot_name), "%s", s->arg);
    } else if (!strcmp(s->cmd, "quit")) {
        SDL_Event e = {0};
        e.type      = SDL_QUIT;
        thsdl_push_event(&e);
    }
}

void thsdl_platform_poll(void) {
    static bool loaded;
    if (!loaded) {
        loaded = true;
        load_script();
        const char *o = getenv("TH_OUT");
        if (o) out_dir = o;
    }
    uint32_t now = thsdl_platform_ticks();
    while (step_next < step_count && steps[step_next].at <= now) run_step(&steps[step_next++]);
}

// ---------------------------------------------------------------- frames

static uint16_t *frame;
static int       frame_w, frame_h;
static uint32_t  frames_done, last_shot, fps_t0, fps_n;

uint16_t *th_soft_frame_begin(int width, int height, int *stride) {
    if (!frame || width != frame_w || height != frame_h) {
        free(frame);
        frame   = malloc(sizeof(uint16_t) * width * height);
        frame_w = width;
        frame_h = height;
    }
    *stride = width;
    return frame;
}

static void save_frame(const char *name) {
    char path[256];
    snprintf(path, sizeof(path), "%s/%s.ppm", out_dir, name);
    FILE *f = fopen(path, "wb");
    if (!f) return;
    fprintf(f, "P6\n%d %d\n255\n", frame_w, frame_h);
    for (int i = 0; i < frame_w * frame_h; i++) {
        uint16_t c      = frame[i];
        uint8_t  rgb[3] = {(uint8_t)((c >> 11) << 3), (uint8_t)(((c >> 5) & 63) << 2), (uint8_t)((c & 31) << 3)};
        fwrite(rgb, 1, 3, f);
    }
    fclose(f);
    fprintf(stderr, "host: frame %s\n", path);
}

void th_soft_frame_end(void) {
    uint32_t now = thsdl_platform_ticks();
    frames_done++;
    fps_n++;
    if (now - fps_t0 >= 5000) {
        struct mallinfo2 mi = mallinfo2();
        fprintf(stderr, "host: %u ms, %.1f frames/s, heap %.1f MB, images %.1f MB, Lua %.1f MB (peak %.1f)\n",
                now, fps_n * 1000.0 / (now - fps_t0), (mi.uordblks + mi.hblkhd) / 1048576.0,
                th_soft_image_bytes / 1048576.0, lua_bytes / 1048576.0, lua_peak / 1048576.0);
        fps_t0 = now;
        fps_n  = 0;
    }
    if (shot_name[0]) {
        save_frame(shot_name);
        shot_name[0] = 0;
    }
    const char *every = getenv("TH_SHOTS");
    if (every && now - last_shot >= (uint32_t)atoi(every)) {
        char name[32];
        snprintf(name, sizeof(name), "t%06u", now);
        save_frame(name);
        last_shot = now;
    }
}

// ---------------------------------------------------------------- audio: to sound.wav in real time

static pthread_t       audio_thread;
static pthread_mutex_t audio_mutex = PTHREAD_MUTEX_INITIALIZER;
static volatile bool   audio_running;
static int             audio_rate;
static FILE           *wav;
static uint32_t        wav_bytes;

static void wav_header(void) {
    uint32_t h[11] = {0x46464952, 36 + wav_bytes, 0x45564157, 0x20746d66, 16, 0x00020001, (uint32_t)audio_rate,
                      (uint32_t)audio_rate * 4, 0x00100004, 0x61746164, wav_bytes};
    fseek(wav, 0, SEEK_SET);
    fwrite(h, 4, 11, wav);
    fseek(wav, 0, SEEK_END);
}

static void *audio_main(void *arg) {
    (void)arg;
    int16_t  buf[2 * 1024];
    uint32_t t0 = thsdl_platform_ticks(), done = 0;
    while (audio_running) {
        uint32_t due = (uint32_t)((uint64_t)(thsdl_platform_ticks() - t0) * audio_rate / 1000);
        while (done + 1024 <= due) {
            pthread_mutex_lock(&audio_mutex);
            thsdl_mix(buf, 1024);
            pthread_mutex_unlock(&audio_mutex);
            fwrite(buf, 4, 1024, wav);
            wav_bytes += 4 * 1024;
            done += 1024;
        }
        usleep(10000);
    }
    return NULL;
}

static void audio_finish(void) {
    if (!wav) return;
    audio_running = false;
    pthread_join(audio_thread, NULL);
    wav_header();
    fclose(wav);
    wav = NULL;
}

bool thsdl_platform_audio_start(int rate) {
    char path[256];
    snprintf(path, sizeof(path), "%s/sound.wav", out_dir);
    wav = fopen(path, "wb");
    if (!wav) return false;
    audio_rate = rate;
    wav_header();
    audio_running = true;
    pthread_create(&audio_thread, NULL, audio_main, NULL);
    atexit(audio_finish);
    fprintf(stderr, "host: audio %d Hz to %s\n", rate, path);
    return true;
}

void thsdl_platform_audio_stop(void) { audio_finish(); }
void thsdl_platform_audio_lock(void) { pthread_mutex_lock(&audio_mutex); }
void thsdl_platform_audio_unlock(void) { pthread_mutex_unlock(&audio_mutex); }

// ---- the host draws no cursor of its own (the game draws it as a sprite); one thread
void thsdl_platform_event_lock(void) {}
void thsdl_platform_event_unlock(void) {}
int  th_soft_cursor_supported(void) { return 0; }
void th_soft_cursor_set(const uint16_t *px, const uint8_t *alpha, int w, int h, int hx, int hy) {
    (void)px, (void)alpha, (void)w, (void)h, (void)hx, (void)hy;
}
int th_soft_frame_clear(void) { return 0; }

// Drawing in bands, as on the badge (TH_BANDS=0: straight into the frame), so the host test checks it.
uint16_t *th_soft_band_buffer(int width, int *rows) {
    static uint16_t *buf;
    static int       buf_width;
    const char      *e = getenv("TH_BANDS");
    if (e && !strcmp(e, "0")) return NULL;
    if (!buf || buf_width != width) {
        free(buf);
        buf       = malloc((size_t)width * 32 * 2);
        buf_width = width;
    }
    *rows = 32;
    return buf;
}

uint16_t *th_soft_band_done(uint16_t *band, int y0, int rows) {
    memcpy(frame + (size_t)y0 * frame_w, band, (size_t)rows * frame_w * 2);
    return band;
}
