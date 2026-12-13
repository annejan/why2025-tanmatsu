idf_component_register(
    SRCS main.c
    PRIV_REQUIRES badge-bsp mmb4l sdlshim fatfs nvs_flash esp_timer
    INCLUDE_DIRS ".")
if(DEFINED ENV{MMB_PROFILE})
    idf_component_optional_requires(PRIVATE tpk_profiler)
endif()
