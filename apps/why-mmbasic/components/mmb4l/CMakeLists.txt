# MMB4L (MMBasic for Linux) built for the ESP32-P4: the source is the mmb4l
# submodule in the app's root; the platform files are its src/common/*_esp32.c.
set(MMB4L ${CMAKE_CURRENT_LIST_DIR}/../../mmb4l/src)

file(GLOB MMB4L_SRCS
    ${MMB4L}/core/*.c
    ${MMB4L}/commands/*.c
    ${MMB4L}/functions/*.c
    ${MMB4L}/operators/*.c
    ${MMB4L}/common/*.c)
list(FILTER MMB4L_SRCS EXCLUDE REGEX "_(linux|windows)\\.c$")
# The Linux file layer works as it is, through why_compat.h.
list(APPEND MMB4L_SRCS ${MMB4L}/common/file_linux.c)
list(APPEND MMB4L_SRCS
    ${MMB4L}/third_party/cJSON.c
    ${MMB4L}/third_party/dr_audio.c
    ${MMB4L}/third_party/hxcmod.c
    ${MMB4L}/third_party/picojpeg.c
    ${MMB4L}/third_party/spbmp.c
    ${MMB4L}/third_party/toojpeg_streaming.cpp
    ${MMB4L}/third_party/upng.c
    ${MMB4L}/main.c)

idf_component_register(
    SRCS ${MMB4L_SRCS} why_compat.c
    INCLUDE_DIRS . ${MMB4L}
    PRIV_INCLUDE_DIRS sys_shim
    REQUIRES sdlshim
    PRIV_REQUIRES fatfs esp_timer vfs)

# Every MMB4L file gets the compatibility header; main() becomes mmb4l_main().
set_source_files_properties(${MMB4L_SRCS} PROPERTIES COMPILE_OPTIONS
    "-include;${CMAKE_CURRENT_LIST_DIR}/why_compat.h")
set_source_files_properties(${MMB4L}/main.c PROPERTIES COMPILE_DEFINITIONS "main=mmb4l_main")
target_compile_options(${COMPONENT_LIB} PRIVATE
    -O2 -funsigned-char -D_REENTRANT
    -Wno-unused-parameter -Wno-missing-field-initializers -Wno-unused-function
    -Wno-unused-result -Wno-unused-variable -Wno-sign-compare -Wno-format-truncation
    -Wno-incompatible-pointer-types -Wno-error)
