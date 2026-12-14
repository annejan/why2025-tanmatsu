// One Must Fall 2097 on the WHY2025 badge: OpenOMF with its software renderer and softmix audio.
// The game's files (freeware since 1999) live in /sd/omf/resources, settings and saves in /sd/omf.
//
// SPDX-License-Identifier: MIT
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "SDL.h"
#include "audio/backends/softmix/softmix_backend.h"
#include "bsp/device.h"
#include "bsp/display.h"
#include "bsp/storage.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_pm.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/idf_additions.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include "video/renderers/software/software_renderer.h"
#include "video/vga_palette.h"

static const char *TAG = "omf";

#define HOME       "/sd/omf"
#define CHECK_FILE HOME "/resources/MAIN.BK"
#define W          320
#define H          200
#define AUDIO_RATE 48000

int openomf_main(int argc, char *argv[]);

static void leave(int code) {
    ESP_LOGI(TAG, "OpenOMF exits (%d): back to the launcher", code);
    fflush(stdout);
    bsp_device_restart_to_launcher();
    for (;;) vTaskDelay(portMAX_DELAY);
}

// ---------------------------------------------------------------- picture

#ifdef OMF_AUTODEMO
// Testing without hands at the badge: skip the intro and start DEMO from the main menu.
static const struct {
    int          at_ms;
    SDL_Scancode key;
} demo_keys[] = {
    {6000, SDL_SCANCODE_ESCAPE},
    {9000, SDL_SCANCODE_DOWN},  {9300, SDL_SCANCODE_DOWN},  {9600, SDL_SCANCODE_DOWN},  {9900, SDL_SCANCODE_DOWN},
    {10200, SDL_SCANCODE_DOWN}, {10500, SDL_SCANCODE_DOWN}, {10800, SDL_SCANCODE_DOWN}, {11500, SDL_SCANCODE_RETURN},
};

// The keys go in from the game's task, where SDL_PollEvent runs. Each is held for 150 ms: menus read the
// keyboard's state once a frame.
static void autodemo_poll(void) {
    static int64_t start;
    static int     next, held = -1;
    int64_t        now = esp_timer_get_time() / 1000;
    if (!start) start = now;
    if (held >= 0 && now - start >= demo_keys[held].at_ms + 150) {
        omfsdl_inject_key(demo_keys[held].key, false);
        held = -1;
    }
    if (held < 0 && next < (int)(sizeof(demo_keys) / sizeof(demo_keys[0])) && now - start >= demo_keys[next].at_ms) {
        ESP_LOGI(TAG, "autodemo: key %d", (int)demo_keys[next].key);
        omfsdl_inject_key(demo_keys[next].key, true);
        held = next++;
    }
}
#endif


static uint16_t  lut[VGA_PALETTE_SIZE];  // palette index -> RGB565
static uint16_t *frame;                  // 320x200 RGB565

static void present(const uint16_t *const *rows, const vga_palette *palette, bool palette_changed, int shake_x,
                    int shake_y) {
    static bool lut_ready;
    if (palette_changed || !lut_ready) {
        for (int i = 0; i < VGA_PALETTE_SIZE; i++) {
            const vga_color c = palette->colors[i];
            lut[i]            = (uint16_t)(((c.r & 0xF8) << 8) | ((c.g & 0xFC) << 3) | (c.b >> 3));
        }
        lut_ready = true;
    }
#ifdef OMF_AUTODEMO
    autodemo_poll();
#endif
    uint16_t *out = omfsdl_frame_begin();
    if (!out) return;
    // The screen shakes when a robot hits a wall: the picture moves, black comes in at the edge.
    for (int y = 0; y < H; y++) {
        uint16_t *dst = out + y * W;
        int       sy  = y - shake_y;
        if (sy < 0 || sy >= H) {
            memset(dst, 0, W * 2);
            continue;
        }
        const uint16_t *src = rows[sy];
        if (shake_x == 0) {
            for (int x = 0; x < W; x++) dst[x] = lut[src[x] & (VGA_PALETTE_SIZE - 1)];
            continue;
        }
        for (int x = 0; x < W; x++) {
            int sx = x - shake_x;
            dst[x] = (sx >= 0 && sx < W) ? lut[src[sx] & (VGA_PALETTE_SIZE - 1)] : 0;
        }
    }
    omfsdl_frame_end();

    // Every 10 s on the log: pictures per second, and how long the game takes between two pictures.
    static int64_t window_start, last;
    static int     frames;
    static int64_t busy;
    int64_t        now = esp_timer_get_time();
    if (last) busy += now - last;
    last = now;
    if (!window_start) window_start = now;
    frames++;
    if (now - window_start >= 10000000) {
        ESP_LOGI(TAG, "%.1f fps, %.1f ms a frame", frames * 1e6 / (now - window_start), busy / 1000.0 / frames);
        window_start = now;
        frames       = 0;
        busy         = 0;
    }
}


// ---------------------------------------------------------------- sound

// The renderer draws every sprite into its index plane: in internal RAM that is several times faster than in
// PSRAM, whose cache the game, the music and the display share.
static void *index_plane;  // reserved at the start, before internal RAM is cut up

static void *index_alloc(size_t size) {
    void *p = index_plane;
    index_plane = NULL;
    if (p) memset(p, 0, size);
    ESP_LOGI(TAG, "index plane %s", p ? "in internal RAM" : "in PSRAM");
    return p;
}
static void index_release(void *ptr) { index_plane = ptr; }

static bool audio_start(unsigned rate) { return omfsdl_audio_start(rate, softmix_render); }
static void audio_stop(void) { omfsdl_audio_stop(); }

// ---------------------------------------------------------------- start


static void game_task(void *arg) {
    static char *argv[] = {"openomf", NULL};
    int          code   = openomf_main(1, argv);
    leave(code);
}

// Fn + Esc leaves, also while the game is loading.
static void watch_task(void *arg) {
    for (;;) {
        if (omfsdl_quit_requested()) {
            vTaskDelay(pdMS_TO_TICKS(1500));  // OpenOMF saves its settings when it sees the quit
            leave(0);
        }
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

static void show_error(const char *text) {
    ESP_LOGE(TAG, "%s", text);
    // Without a font: a red screen, the log tells why. Then back to the launcher.
    for (int i = 0; i < W * H; i++) frame[i] = 0xA000;
    omfsdl_present_rgb565(frame, W, H);
    vTaskDelay(pdMS_TO_TICKS(5000));
    leave(1);
}

void app_main(void) {
    esp_err_t res = nvs_flash_init();
    if (res == ESP_ERR_NVS_NO_FREE_PAGES || res == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        // Never erase here: the launcher's settings (WiFi) live in NVS.
        ESP_LOGE(TAG, "NVS: %s", esp_err_to_name(res));
    }
    index_plane = heap_caps_malloc(W * H * 2, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
#if CONFIG_PM_ENABLE
    // A game wants the CPU at full speed all the time, not scaled down between frames.
    esp_pm_lock_handle_t pm_lock = NULL;
    if (esp_pm_lock_create(ESP_PM_CPU_FREQ_MAX, 0, "omf", &pm_lock) == ESP_OK) esp_pm_lock_acquire(pm_lock);
#endif
    frame = heap_caps_calloc(W * H, 2, MALLOC_CAP_SPIRAM);
    if (!frame || !omfsdl_badge_init()) {
        ESP_LOGE(TAG, "no display");
        bsp_device_restart_to_launcher();
    }

    struct stat st;
    if (bsp_storage_mount(BSP_STORAGE_TYPE_SDCARD, "/sd") != ESP_OK || stat("/sd", &st) != 0) {
        show_error("no SD card");
    }
    if (stat(CHECK_FILE, &st) != 0) {
        show_error("no game data: put the OpenOMF files in " HOME "/resources (see the README)");
    }
    setenv("HOME", HOME, 1);
    setenv("OPENOMF_RESOURCE_PATH", HOME, 1);
    setenv("OPENOMF_CONFIG_PATH", HOME, 1);
    setenv("OPENOMF_STATE_PATH", HOME, 1);

    software_renderer_set_index_allocator(index_alloc, index_release);
    software_renderer_set_present(present);
    softmix_set_output(AUDIO_RATE, audio_start, audio_stop);

    xTaskCreatePinnedToCore(watch_task, "watch", 3072, NULL, 3, NULL, 1);

    TaskHandle_t t;
    if (xTaskCreatePinnedToCoreWithCaps(game_task, "omf", 64 * 1024, NULL, 4, &t, 0,
                                        MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT) != pdPASS &&
        xTaskCreatePinnedToCoreWithCaps(game_task, "omf", 128 * 1024, NULL, 4, &t, 0, MALLOC_CAP_SPIRAM) !=
            pdPASS) {
        ESP_LOGE(TAG, "no memory for the game's stack");
        bsp_device_restart_to_launcher();
    }
}
