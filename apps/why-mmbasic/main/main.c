// MMBasic on the WHY2025 badge: MMB4L (MMBasic for Linux) with the screen as its console,
// as on the PicoCalc. Programs and settings live in /sd/mmbasic.
//
// SPDX-License-Identifier: MIT
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

#include "SDL.h"
#include "bsp/device.h"
#include "bsp/storage.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/idf_additions.h"
#include "freertos/task.h"
#include "nvs.h"
#include "nvs_flash.h"

static const char *TAG = "mmbasic";

#define HOME "/sd/mmbasic"

int mmb4l_main(int argc, char *argv[]);
int why_chdir(const char *path);

void why_platform_exit(int code) {
    ESP_LOGI(TAG, "MMBasic exits (%d): back to the launcher", code);
    fflush(stdout);
    bsp_device_restart_to_launcher();
    for (;;) vTaskDelay(portMAX_DELAY);
}

#ifdef MMB_PROFILE
#include "tpk_profiler.h"
static void profile_task(void *arg) {
    vTaskDelay(pdMS_TO_TICKS(20000));
    tpk_profiler_start((TaskHandle_t)arg, 0);
    vTaskDelay(pdMS_TO_TICKS(15000));
    tpk_profiler_stop(HOME "/prof.bin");
    ESP_LOGI(TAG, "profile written");
    vTaskDelete(NULL);
}
#endif

static void basic_task(void *arg) {
    static char *argv[] = {"mmbasic", NULL};
    int          code   = mmb4l_main(1, argv);
    why_platform_exit(code);
}

// Fn + Esc leaves, even when a program never looks at the keyboard.
static void watch_task(void *arg) {
    for (;;) {
        if (sdlshim_quit_requested()) why_platform_exit(0);
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

void app_main(void) {
    esp_err_t res = nvs_flash_init();
    if (res == ESP_ERR_NVS_NO_FREE_PAGES || res == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        // Never erase here: the launcher's settings (WiFi) live in NVS.
        ESP_LOGE(TAG, "NVS: %s", esp_err_to_name(res));
    }
    if (!sdlshim_badge_init()) {
        ESP_LOGE(TAG, "no display");
        bsp_device_restart_to_launcher();
    }

    struct stat st;
    if (bsp_storage_mount(BSP_STORAGE_TYPE_SDCARD, "/sd") != ESP_OK || stat("/sd", &st) != 0) {
        ESP_LOGE(TAG, "no SD card");
    }
    if (stat(HOME, &st) != 0 && mkdir(HOME, 0775) != 0) {
        ESP_LOGE(TAG, "cannot make %s: %s", HOME, strerror(errno));
    }
    setenv("HOME", HOME, 1);
    // The launcher's time zone (Settings), as a POSIX TZ string in NVS
    char        tz[64] = "UTC0";
    size_t      tz_len = sizeof(tz);
    nvs_handle_t nvs;
    if (nvs_open("system", NVS_READONLY, &nvs) == ESP_OK) {
        if (nvs_get_str(nvs, "tz", tz, &tz_len) != ESP_OK) strcpy(tz, "UTC0");
        nvs_close(nvs);
    }
    setenv("TZ", tz, 1);
    tzset();
    why_chdir(HOME);

    xTaskCreatePinnedToCore(watch_task, "watch", 3072, NULL, 3, NULL, 1);

    // MMBasic recurses while it evaluates expressions and runs subroutines: a big stack.
    TaskHandle_t t;
    if (xTaskCreatePinnedToCoreWithCaps(basic_task, "basic", 64 * 1024, NULL, 4, &t, 0,
                                        MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT) != pdPASS &&
        xTaskCreatePinnedToCoreWithCaps(basic_task, "basic", 128 * 1024, NULL, 4, &t, 0,
                                        MALLOC_CAP_SPIRAM) != pdPASS) {
        ESP_LOGE(TAG, "no memory for the interpreter's stack");
        bsp_device_restart_to_launcher();
    }
#ifdef MMB_PROFILE
    xTaskCreatePinnedToCore(profile_task, "profstart", 4096, t, 3, NULL, 1);
#endif
}
