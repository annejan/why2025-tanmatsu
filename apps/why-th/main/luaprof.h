// A sampling profiler for the game's Lua code (TH_PROFILE builds). SPDX-License-Identifier: MIT
#pragma once
#include "lua.h"

void luaprof_attach(lua_State *L);  // when the state is made (sets its count hook)
void luaprof_start(void);
void luaprof_stop(const char *path);  // a text report, by time including callees
