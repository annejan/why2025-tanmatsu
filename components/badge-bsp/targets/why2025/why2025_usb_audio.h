// SPDX-License-Identifier: MIT
// Headphones through a USB audio device on the WHY2025's bottom USB-C port (badge_bsp_usb_audio.c).
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "esp_err.h"

// Installs the USB host (or shares the app's) and the UAC driver; a device that is plugged in is used from then on.
esp_err_t why2025_usb_audio_start(void);

// True while a USB audio device is open and streaming.
bool why2025_usb_audio_connected(void);

// True once started: the bottom USB-C port stays with the P4.
bool why2025_usb_audio_owns_port(void);

// 16-bit frames (stereo or mono) at src_rate, scaled by gain_q15 (32768 = unity), to the device.
// ESP_ERR_INVALID_STATE when no device is connected: play them on the speaker then.
esp_err_t why2025_usb_audio_write(const int16_t* in, size_t frames, bool stereo, uint32_t src_rate, int32_t gain_q15,
                                  uint32_t timeout_ms);

// The master volume, set on the device itself (0 mutes it).
void why2025_usb_audio_set_volume(uint8_t percentage);
