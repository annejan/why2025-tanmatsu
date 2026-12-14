// CorsixTH only needs zlib's crc32 (TH.CRC32File); the ROM has it. SPDX-License-Identifier: MIT
#pragma once
#include <stddef.h>
#include <stdint.h>

#include "esp_rom_crc.h"

typedef unsigned long uLong;
typedef unsigned int  uInt;
typedef uint8_t       Bytef;

static inline uLong crc32(uLong crc, const Bytef *buf, uInt len) {
    if (!buf) return 0;
    return esp_rom_crc32_le((uint32_t)crc, buf, len);
}
