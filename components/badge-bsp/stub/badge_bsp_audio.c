#include <stdint.h>
#include "bsp/audio.h"
#include "esp_err.h"

esp_err_t __attribute__((weak)) bsp_audio_initialize(void) {
    return ESP_OK;
}

esp_err_t __attribute__((weak)) bsp_audio_set_rate(uint32_t rate) {
    return ESP_ERR_NOT_SUPPORTED;
}

esp_err_t __attribute__((weak)) bsp_audio_get_volume(float* out_percentage) {
    return ESP_ERR_NOT_SUPPORTED;
}

esp_err_t __attribute__((weak)) bsp_audio_set_volume(float percentage) {
    return ESP_ERR_NOT_SUPPORTED;
}

esp_err_t __attribute__((weak)) bsp_audio_set_amplifier(bool enable) {
    return ESP_ERR_NOT_SUPPORTED;
}

esp_err_t __attribute__((weak)) bsp_audio_set_amplifier_force(bool force) {
    return ESP_ERR_NOT_SUPPORTED;
}

esp_err_t __attribute__((weak)) bsp_audio_get_i2s_handle(i2s_chan_handle_t* out_handle) {
    return ESP_ERR_NOT_SUPPORTED;
}

esp_err_t __attribute__((weak)) bsp_audio_get_master_volume(uint8_t* out_percentage) {
    return ESP_ERR_NOT_SUPPORTED;
}

esp_err_t __attribute__((weak)) bsp_audio_set_master_volume(uint8_t percentage) {
    return ESP_ERR_NOT_SUPPORTED;
}

#include "bsp/audio_output.h"

esp_err_t __attribute__((weak)) bsp_audio_get_output(bsp_audio_output_t* out_output) {
    if (out_output) *out_output = BSP_AUDIO_OUTPUT_SPEAKER;
    return ESP_OK;
}

esp_err_t __attribute__((weak)) bsp_audio_set_output(bsp_audio_output_t output) {
    return output == BSP_AUDIO_OUTPUT_SPEAKER ? ESP_OK : ESP_ERR_NOT_SUPPORTED;
}

bool __attribute__((weak)) bsp_audio_usb_connected(void) {
    return false;
}
