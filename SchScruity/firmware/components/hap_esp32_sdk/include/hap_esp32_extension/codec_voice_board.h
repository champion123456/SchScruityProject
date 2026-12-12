/*
 * ESP32 Codec Voice Board Descriptor —— 平台 Extension 层：Codec 型音频板描述
 *
 * Codec 型音频板的可选只读局部视图。
 */
#ifndef HAP_ESP32_EXTENSION_CODEC_VOICE_BOARD_H
#define HAP_ESP32_EXTENSION_CODEC_VOICE_BOARD_H

#include <stdint.h>

#include <hap/audio.h>
#include <hap_esp32_extension/voice_board.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_ESP32_CODEC_VOICE_BOARD_DESCRIPTOR_VERSION UINT32_C(1)

/*
 * Codec Voice Board Descriptor 是 Codec 型音频板（I2C 控制的转换器共享一个
 * 全双工 I2S 时钟树）的可选只读局部视图，供 Board-aware Codec Audio Adapter
 * 使用；与直连型的 hap_esp32_voice_board_descriptor_t 并列，互不替代。
 */
typedef struct {
  uint32_t size;
  uint32_t version;
  const char *canonical_id;
  hap_esp32_voice_button_descriptor_t button;
  /* Control plane: shared I2C bus, converter and expander addresses. */
  int32_t i2c_port;
  int32_t i2c_sda_gpio;
  int32_t i2c_scl_gpio;
  uint32_t i2c_clock_hz;
  uint32_t dac_address;
  uint32_t adc_address;
  uint32_t expander_address;
  uint32_t amplifier_enable_pin;
  /* Data plane: one full-duplex I2S controller. */
  int32_t i2s_port;
  int32_t mclk_gpio;
  int32_t bclk_gpio;
  int32_t ws_gpio;
  int32_t din_gpio;
  int32_t dout_gpio;
  hap_audio_format_t source_format;
  hap_audio_format_t sink_format;
  uint32_t maximum_frame_samples;
} hap_esp32_codec_voice_board_descriptor_t;

#ifdef __cplusplus
}
#endif

#endif
