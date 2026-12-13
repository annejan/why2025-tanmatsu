// SPDX-License-Identifier: MIT
// Where the badge's sound goes. Only the WHY2025 has a choice: its speaker amplifier, or headphones through a
// USB audio (UAC 1.0) dongle on the bottom USB-C port. Other badges always answer "speaker".
#pragma once

#include <stdbool.h>
#include "esp_err.h"

typedef enum {
    BSP_AUDIO_OUTPUT_SPEAKER = 0,  // the built-in speaker
    BSP_AUDIO_OUTPUT_USB     = 1,  // a USB audio device when one is connected, else the speaker
} bsp_audio_output_t;

// The setting, kept in NVS. A change applies from the next start of an app (the launcher included).
esp_err_t bsp_audio_get_output(bsp_audio_output_t* out_output);
esp_err_t bsp_audio_set_output(bsp_audio_output_t output);

// True while sound goes to a connected USB audio device.
bool bsp_audio_usb_connected(void);
