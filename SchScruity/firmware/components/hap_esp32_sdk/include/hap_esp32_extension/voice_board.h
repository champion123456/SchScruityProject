/*
 * ESP32 Voice Board Descriptor —— 平台 Extension 层：直连型音频板描述
 *
 * 直连型音频板（独立 I2S 麦克风 + 扬声器）的可选只读局部视图。
 */
#ifndef HAP_ESP32_EXTENSION_VOICE_BOARD_H
#define HAP_ESP32_EXTENSION_VOICE_BOARD_H

#include <stdint.h>

#include <hap/audio.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_ESP32_VOICE_BOARD_DESCRIPTOR_VERSION UINT32_C(2)
#define HAP_ESP32_VOICE_BUTTON_DESCRIPTOR_VERSION UINT32_C(1)
#define HAP_ESP32_VOICE_I2S_DESCRIPTOR_VERSION UINT32_C(2)

#define HAP_ESP32_VOICE_I2S_SLOT_MASK_DEFAULT UINT32_C(0)
#define HAP_ESP32_VOICE_I2S_SLOT_MASK_LEFT UINT32_C(1)
#define HAP_ESP32_VOICE_I2S_SLOT_MASK_RIGHT UINT32_C(2)

#define HAP_ESP32_BUTTON_ACTIVE_LOW UINT32_C(0)
#define HAP_ESP32_BUTTON_ACTIVE_HIGH UINT32_C(1)

typedef struct {
  uint32_t size;
  uint32_t version;
  int32_t gpio_num;
  uint32_t active_level;
} hap_esp32_voice_button_descriptor_t;

typedef struct {
  uint32_t size;
  uint32_t version;
  int32_t port;
  int32_t bclk_gpio;
  int32_t ws_gpio;
  int32_t data_gpio;
  uint32_t physical_slot_bits;
  /* Zero preserves the legacy left-slot default. */
  uint32_t slot_mask;
} hap_esp32_voice_i2s_descriptor_t;

/*
 * Voice Board Descriptor 是可选的只读局部视图，供内置 Board-aware Audio/Button
 * Adapter 使用。它不声明本结构体中未出现的资源，也不是自定义 Provider 的
 * 强制依赖。
 */
typedef struct {
  uint32_t size;
  uint32_t version;
  const char *canonical_id;
  hap_esp32_voice_button_descriptor_t button;
  hap_esp32_voice_i2s_descriptor_t microphone;
  hap_esp32_voice_i2s_descriptor_t speaker;
  hap_audio_format_t source_format;
  hap_audio_format_t sink_format;
  uint32_t microphone_right_shift_bits;
  uint32_t maximum_frame_samples;
} hap_esp32_voice_board_descriptor_t;

#ifdef __cplusplus
}
#endif

#endif
