# CorsixTH (the fork in ../../corsixth, branch why2025) with its software renderer. SPDX-License-Identifier: MIT
set(TH ${CMAKE_CURRENT_SOURCE_DIR}/../../corsixth)
set(SRC ${TH}/CorsixTH/Src)
idf_component_register(
    SRCS ${SRC}/random.c ${SRC}/bootstrap.cpp ${SRC}/iso_fs.cpp ${SRC}/lua_rnc.cpp ${SRC}/midi_player.cpp
         ${SRC}/persist_lua.cpp ${SRC}/run_length_encoder.cpp ${SRC}/sdl_audio.cpp ${SRC}/sdl_core.cpp
         ${SRC}/sdl_wm.cpp ${SRC}/th.cpp ${SRC}/th_gfx.cpp ${SRC}/th_gfx_font.cpp ${SRC}/th_gfx_soft.cpp
         ${SRC}/th_lua.cpp ${SRC}/th_lua_anims.cpp ${SRC}/th_lua_gfx.cpp ${SRC}/th_lua_iso.cpp
         ${SRC}/th_lua_lfs_ext.cpp ${SRC}/th_lua_map.cpp ${SRC}/th_lua_midi.cpp ${SRC}/th_lua_movie.cpp
         ${SRC}/th_lua_sound.cpp ${SRC}/th_lua_strings.cpp ${SRC}/th_lua_ui.cpp ${SRC}/th_map.cpp
         ${SRC}/th_map_overlays.cpp ${SRC}/th_movie.cpp ${SRC}/th_pathfind.cpp ${SRC}/th_sound.cpp
         ${SRC}/th_strings.cpp ${SRC}/xmi2mid.cpp ${SRC}/main.cpp ${TH}/libs/rnc/rnc.cpp ${TH}/CorsixTH/SrcUnshared/main.cpp entry.cpp
    INCLUDE_DIRS . ${SRC}
    PRIV_INCLUDE_DIRS esp ${TH}/libs/rnc
    REQUIRES lua thsdl
    PRIV_REQUIRES lpeg lfs espressif__freetype esp_rom)
# The game's main() is started from the app's main task.
set_source_files_properties(${TH}/CorsixTH/SrcUnshared/main.cpp PROPERTIES COMPILE_DEFINITIONS "main=corsixth_main")
target_compile_options(${COMPONENT_LIB} PRIVATE -Wno-unused-variable -Wno-unused-but-set-variable
    -Wno-unused-function -Wno-missing-field-initializers -Wno-sign-compare -Wno-format -Wno-error)
