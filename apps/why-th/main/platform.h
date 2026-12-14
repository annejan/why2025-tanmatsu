// The badge side of thsdl (platform.c). SPDX-License-Identifier: MIT
#pragma once
#include <stdbool.h>

// Display, keyboard and sound; after bsp_device_initialize().
bool platform_init(void);
// Fn + Esc was pressed.
bool platform_quit_requested(void);
