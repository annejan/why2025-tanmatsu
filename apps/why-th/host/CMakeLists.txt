# Host test build of the badge port: the same software renderer and SDL stand-in (thsdl), with a
# platform layer (host_platform.c) that writes frames to image files and takes input from a script.
# Not part of the badge build. SPDX-License-Identifier: MIT
cmake_minimum_required(VERSION 3.16)
project(th_host C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_C_STANDARD 11)

set(APP ${CMAKE_CURRENT_SOURCE_DIR}/..)
set(CORSIXTH_DIR ${APP}/corsixth CACHE PATH "CorsixTH source (the fork)")
set(SRC ${CORSIXTH_DIR}/CorsixTH/Src)

file(GLOB LUA_SRC ${APP}/components/lua/lua/l*.c)
list(FILTER LUA_SRC EXCLUDE REGEX "/(lua|luac|ltests)\\.c$")
file(GLOB LPEG_SRC ${APP}/components/lpeg/lpeg/lp*.c)
find_package(Freetype REQUIRED)
find_package(ZLIB REQUIRED)

add_executable(th_host
  ${LUA_SRC} ${LPEG_SRC} ${APP}/components/lfs/luafilesystem/src/lfs.c
  ${APP}/components/thsdl/thsdl.c ${APP}/components/thsdl/thsdl_mixer.c
  ${CORSIXTH_DIR}/libs/rnc/rnc.cpp
  ${SRC}/random.c ${SRC}/bootstrap.cpp ${SRC}/iso_fs.cpp ${SRC}/lua_rnc.cpp ${SRC}/midi_player.cpp
  ${SRC}/persist_lua.cpp ${SRC}/run_length_encoder.cpp ${SRC}/sdl_audio.cpp ${SRC}/sdl_core.cpp
  ${SRC}/sdl_wm.cpp ${SRC}/th.cpp ${SRC}/th_gfx.cpp ${SRC}/th_gfx_font.cpp ${SRC}/th_gfx_soft.cpp
  ${SRC}/th_lua.cpp ${SRC}/th_lua_anims.cpp ${SRC}/th_lua_gfx.cpp ${SRC}/th_lua_iso.cpp
  ${SRC}/th_lua_lfs_ext.cpp ${SRC}/th_lua_map.cpp ${SRC}/th_lua_midi.cpp ${SRC}/th_lua_movie.cpp
  ${SRC}/th_lua_sound.cpp ${SRC}/th_lua_strings.cpp ${SRC}/th_lua_ui.cpp ${SRC}/th_map.cpp
  ${SRC}/th_map_overlays.cpp ${SRC}/th_movie.cpp ${SRC}/th_pathfind.cpp ${SRC}/th_sound.cpp
  ${SRC}/th_strings.cpp ${SRC}/xmi2mid.cpp ${SRC}/main.cpp
  ${CORSIXTH_DIR}/CorsixTH/SrcUnshared/main.cpp
  host_platform.c)
target_include_directories(th_host PRIVATE
  ${APP}/components/corsixth ${APP}/components/thsdl/include ${APP}/components/lua/lua
  ${APP}/components/lpeg/lpeg ${APP}/components/lfs/luafilesystem/src ${CORSIXTH_DIR}/libs/rnc ${SRC})
target_compile_definitions(th_host PRIVATE LUA_USE_LINUX
  CORSIX_TH_INTERPRETER_PATH="${CORSIXTH_DIR}/CorsixTH/CorsixTH.lua")
target_link_libraries(th_host PRIVATE Freetype::Freetype ZLIB::ZLIB m pthread dl "-Wl,--wrap=luaL_newstate")
