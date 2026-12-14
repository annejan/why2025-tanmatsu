// A sampling profiler for the game's Lua code (TH_PROFILE builds). SPDX-License-Identifier: MIT
//
// A timer counts milliseconds; Lua's count hook (every 100 instructions) gives the ones counted since the
// last hook to the Lua functions on the stack: the innermost one as "self", every one as "total". Time spent
// in C functions that Lua calls lands on the Lua function that called them (at its next hook), so "self" is
// "this function and the C it calls directly". Time outside Lua (the C main loop) lands on the next Lua code.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "lauxlib.h"
#include "lua.h"
#include "luaprof.h"

static const char *TAG = "luaprof";

#define SLOTS     2048
#define KEY_LEN   72
#define MAX_DEPTH 48

typedef struct {
    char     key[KEY_LEN];
    uint32_t self, total;
} slot_t;

static slot_t           *slots;
static volatile uint32_t ticks;  // milliseconds not yet given to a sample
static bool              running;
static uint32_t          samples;
static esp_timer_handle_t timer;
static lua_State         *prof_L;

static void on_timer(void *arg) {
    (void)arg;
    ticks++;
}

static slot_t *find(const char *key) {
    uint32_t h = 2166136261u;
    for (const char *p = key; *p; p++) h = (h ^ (uint8_t)*p) * 16777619u;
    for (uint32_t i = 0; i < SLOTS; i++) {
        slot_t *s = &slots[(h + i) % SLOTS];
        if (!s->key[0]) {
            snprintf(s->key, KEY_LEN, "%s", key);
            return s;
        }
        if (!strcmp(s->key, key)) return s;
    }
    return NULL;
}

static void hook(lua_State *L, lua_Debug *ar) {
    (void)ar;
    if (!ticks || !running) return;
    uint32_t w = ticks;  // the milliseconds since the last sample, C calls included
    ticks      = 0;
    samples += w;
    const char *seen[MAX_DEPTH];
    int         n_seen = 0;
    lua_Debug   d;
    for (int level = 0; level < MAX_DEPTH && lua_getstack(L, level, &d); level++) {
        if (!lua_getinfo(L, "Sn", &d) || d.what[0] == 'C') continue;
        char key[KEY_LEN];
        snprintf(key, sizeof(key), "%s:%d %s", d.short_src, d.linedefined, d.name ? d.name : "?");
        slot_t *s = find(key);
        if (!s) continue;
        if (n_seen == 0) s->self += w;
        bool again = false;  // recursion: count a function once per sample
        for (int i = 0; i < n_seen; i++) again |= seen[i] == s->key;
        if (!again) {
            s->total += w;
            seen[n_seen++] = s->key;
        }
    }
}

void luaprof_attach(lua_State *L) {
    prof_L = L;
    lua_sethook(L, hook, LUA_MASKCOUNT, 100);
}

void luaprof_start(void) {
    if (!prof_L) return;
    if (!slots) slots = heap_caps_calloc(SLOTS, sizeof(slot_t), MALLOC_CAP_SPIRAM);
    if (!slots) return;
    const esp_timer_create_args_t args = {.callback = on_timer, .name = "luaprof"};
    if (!timer && esp_timer_create(&args, &timer) != ESP_OK) return;
    samples = 0;
    ticks   = 0;
    running = true;
    esp_timer_start_periodic(timer, 1000);
    ESP_LOGI(TAG, "on");
}

static int by_total(const void *a, const void *b) {
    return (int)((const slot_t *)b)->total - (int)((const slot_t *)a)->total;
}

void luaprof_stop(const char *path) {
    if (!running) return;
    running = false;
    esp_timer_stop(timer);
    qsort(slots, SLOTS, sizeof(slot_t), by_total);
    FILE *f = fopen(path, "w");
    if (!f) return;
    fprintf(f, "%u samples (1 ms each)\n total%%  self%%  function\n", (unsigned)samples);
    for (int i = 0; i < SLOTS && slots[i].key[0]; i++) {
        if (slots[i].total * 1000 < samples) break;  // below 0.1%
        fprintf(f, "%6.1f %6.1f  %s\n", 100.0 * slots[i].total / samples, 100.0 * slots[i].self / samples,
                slots[i].key);
    }
    fclose(f);
    ESP_LOGI(TAG, "%u samples written to %s", (unsigned)samples, path);
}
