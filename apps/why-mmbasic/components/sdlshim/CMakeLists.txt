idf_component_register(
    SRCS sdlshim.c
    INCLUDE_DIRS include
    PRIV_REQUIRES badge-bsp esp_driver_ppa esp_driver_i2s esp_lcd esp_mm esp_timer)
