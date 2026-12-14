// Basic SDL 2 types for the thsdl shim. SPDX-License-Identifier: MIT
#pragma once
#include <ctype.h>
#include <math.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef uint8_t  Uint8;
typedef int8_t   Sint8;
typedef uint16_t Uint16;
typedef int16_t  Sint16;
typedef uint32_t Uint32;
typedef int32_t  Sint32;
typedef uint64_t Uint64;
typedef int64_t  Sint64;
typedef enum { SDL_FALSE = 0, SDL_TRUE = 1 } SDL_bool;
#define SDLCALL
#define DECLSPEC
#define SDL_FORCE_INLINE static inline
#define SDL_COMPILE_TIME_ASSERT(name, x)
#define SDL_static_cast(type, expr) ((type)(expr))
#define SDL_arraysize(a) (sizeof(a) / sizeof((a)[0]))
