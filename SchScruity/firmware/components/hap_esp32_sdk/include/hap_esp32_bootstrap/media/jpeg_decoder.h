/* ESP32 JPEG decoder -- Composition utility producing an owned RGB565 Frame. */
#ifndef HAP_ESP32_BOOTSTRAP_MEDIA_JPEG_DECODER_H
#define HAP_ESP32_BOOTSTRAP_MEDIA_JPEG_DECODER_H

#include <stdint.h>

#include <hap/error.h>
#include <hap/media/frame.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_ESP32_JPEG_DECODE_CONFIG_VERSION UINT32_C(1)

typedef uint32_t hap_esp32_jpeg_scale_t;
#define HAP_ESP32_JPEG_SCALE_1 UINT32_C(1)
#define HAP_ESP32_JPEG_SCALE_1_2 UINT32_C(2)
#define HAP_ESP32_JPEG_SCALE_1_4 UINT32_C(3)
#define HAP_ESP32_JPEG_SCALE_1_8 UINT32_C(4)

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_media_frame_t *jpeg_frame;
  hap_esp32_jpeg_scale_t scale;
  uint32_t output_in_external_memory;
} hap_esp32_jpeg_decode_config_t;

#define HAP_ESP32_JPEG_DECODE_CONFIG_INITIALIZER(jpeg_frame_)               \
  {(uint32_t)sizeof(hap_esp32_jpeg_decode_config_t),                         \
   HAP_ESP32_JPEG_DECODE_CONFIG_VERSION, (jpeg_frame_),                     \
   HAP_ESP32_JPEG_SCALE_1, UINT32_C(1)}

/*
 * Decodes synchronously into a new little-endian RGB565 Frame. The returned
 * Frame owns its pixel buffer; caller releases it with hap_media_frame_release.
 * jpeg_frame is borrowed for this call and may be released after return.
 */
hap_status_t hap_esp32_jpeg_decode_frame(
    const hap_esp32_jpeg_decode_config_t *config,
    hap_media_frame_t **out_rgb565_frame);

#ifdef __cplusplus
}
#endif

#endif
