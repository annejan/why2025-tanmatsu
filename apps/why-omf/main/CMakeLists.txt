idf_component_register(
    SRCS main.c
    PRIV_REQUIRES badge-bsp openomf omfsdl fatfs nvs_flash esp_timer esp_pm
    INCLUDE_DIRS ".")
# OMF_AUTODEMO=1 ./build.sh: skips the intro and starts DEMO by itself (for testing).
if(DEFINED ENV{OMF_AUTODEMO})
    target_compile_definitions(${COMPONENT_LIB} PRIVATE OMF_AUTODEMO)
endif()
