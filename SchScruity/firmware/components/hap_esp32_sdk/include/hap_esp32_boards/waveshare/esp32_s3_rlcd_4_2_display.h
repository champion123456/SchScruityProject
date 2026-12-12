#ifndef HAP_ESP32_BOARDS_WAVESHARE_ESP32_S3_RLCD_4_2_DISPLAY_H
#define HAP_ESP32_BOARDS_WAVESHARE_ESP32_S3_RLCD_4_2_DISPLAY_H

#include <stdint.h>

#include <hap_esp32_bootstrap/output/display/monochrome.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_ESP32_BOARD_WAVESHARE_ESP32_S3_RLCD_4_2_DISPLAY_PROVIDER_ID     \
  "display.waveshare.esp32-s3-rlcd-4.2.st7305"
#define HAP_ESP32_BOARD_WAVESHARE_ESP32_S3_RLCD_4_2_DISPLAY_WIDTH          \
  UINT32_C(400)
#define HAP_ESP32_BOARD_WAVESHARE_ESP32_S3_RLCD_4_2_DISPLAY_HEIGHT         \
  UINT32_C(300)
#define                                                                      \
  HAP_ESP32_BOARD_WAVESHARE_ESP32_S3_RLCD_4_2_DISPLAY_MAX_TRANSFER_LINES  \
  UINT32_C(16)

/*
 * Framework-owned Display preset for Waveshare ESP32-S3-RLCD-4.2.
 *
 * The returned immutable configuration binds the RGB565-to-MONO1 Device
 * Provider to the SDK's generic ST7305 full-frame sink and this Board's
 * internal Panel Profile. The Profile owns the 400x300 dimensions, address
 * window, orientation, reset/wake timing and initialization sequence; the
 * Board config owns SPI2 wiring (SCLK 11, MOSI 12, DC 5, CS 40, RESET 41),
 * bus speed and the RGB565 byte-order fact.
 * Product code therefore does not copy a controller driver, pin table,
 * initialization table, shadow buffer or conversion loop.
 *
 *   #include <hap_esp32_boards/waveshare/esp32_s3_rlcd_4_2_display.h>
 *
 *   hap_display_device_provider_t *provider = NULL;
 *   hap_status_t status =
 *       hap_esp32_bootstrap_monochrome_device_provider_create(
 *           hap_esp32_board_waveshare_esp32_s3_rlcd_4_2_display_config(),
 *           &provider);
 *
 * The pointer has static lifetime and must not be changed or freed. While the
 * Provider is started it exclusively owns the listed SPI/GPIO resources; do
 * not initialize the Waveshare LCD driver or another ST7305 driver in the same
 * Product. No external esp_lcd controller package is required for this preset.
 *
 * The matching packaged CMake Board Profile exports
 * HAP_ESP32_BOARD_WAVESHARE_ESP32_S3_RLCD_4_2_DISPLAY_SWAP_COLOR_BYTES for
 * host-side RGB565 asset generation. Product CMake must consume that value
 * instead of maintaining another manual 0/1 convention.
 *
 * This preset describes only Display data-plane hardware. Button, RTC, power,
 * partition layout, sdkconfig, scenes, text and expression assets remain
 * separate Composition/Product concerns.
 */
const hap_esp32_monochrome_device_config_t *
hap_esp32_board_waveshare_esp32_s3_rlcd_4_2_display_config(void);

#ifdef __cplusplus
}
#endif

#endif
