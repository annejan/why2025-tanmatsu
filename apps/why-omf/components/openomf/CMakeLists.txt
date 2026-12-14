# OpenOMF (MIT, ../../openomf/LICENSE) with the software renderer and the softmix audio backend of the why2025
# branch: no OpenGL, no SDL audio. Settings are not saved (no libconfuse), no mods (no zip).
set(O ${CMAKE_CURRENT_LIST_DIR}/../../openomf)
if(NOT EXISTS ${O}/src/main.c)
    message(FATAL_ERROR "OpenOMF is missing. Run: git submodule update --init apps/why-omf/openomf")
endif()
file(GLOB_RECURSE omf_srcs ${O}/src/*/*.c)
list(FILTER omf_srcs EXCLUDE REGEX "/src/vendored/(argtable|zip)/")
list(FILTER omf_srcs EXCLUDE REGEX "/src/audio/backends/")
list(FILTER omf_srcs EXCLUDE REGEX "/src/video/renderers/")
list(FILTER omf_srcs EXCLUDE REGEX "/(sound|music)_sources/null_")
list(APPEND omf_srcs
    ${O}/src/main.c ${O}/src/engine.c
    ${O}/src/video/renderers/software/software_renderer.c
    ${O}/src/audio/backends/softmix/softmix_backend.c)
idf_component_register(
    SRCS ${omf_srcs}
    INCLUDE_DIRS ${O}/src
    REQUIRES omfsdl enet
    PRIV_REQUIRES libxmp)
target_compile_definitions(${COMPONENT_LIB} PUBLIC USE_EXTENDED_PALETTE)
# console_close is also an ESP-IDF function (esp_stdio)
target_compile_definitions(${COMPONENT_LIB} PRIVATE OMF_HAVE_UCHAR_H console_close=omf_console_close)
set_source_files_properties(${O}/src/main.c PROPERTIES COMPILE_DEFINITIONS "SHA1_HASH=\"\";main=openomf_main;LOG_TO_STDERR")
set_source_files_properties(${O}/src/game/utils/version.c PROPERTIES COMPILE_DEFINITIONS
    "V_MAJOR=0;V_MINOR=8;V_PATCH=6;V_LABEL=\"-why2025\"")
set_source_files_properties(${O}/src/video/video.c PROPERTIES COMPILE_DEFINITIONS ENABLE_SOFTWARE_RENDERER)
set_source_files_properties(${O}/src/audio/audio.c PROPERTIES COMPILE_DEFINITIONS ENABLE_SOFTMIX_AUDIO_BACKEND)
target_compile_options(${COMPONENT_LIB} PRIVATE -Wno-unused-variable -Wno-unused-function -Wno-format
    -Wno-unused-but-set-variable -Wno-char-subscripts -Wno-maybe-uninitialized)
