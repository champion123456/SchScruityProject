/*
 * ESP32 LEDC LED —— 平台 Bootstrap 层：单通道可调光 LED Provider
 *
 * 通过 espressif/led_indicator 的 LEDC Device 实现 LED Provider SPI。
 */
#ifndef HAP_ESP32_BOOTSTRAP_OUTPUT_LEDC_LED_H
#define HAP_ESP32_BOOTSTRAP_OUTPUT_LEDC_LED_H

#include <stdint.h>

#include <hap/error.h>
#include <hap/output/led/led.h>
#include <hap_bootstrap/output/led/led_runtime.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_ESP32_LEDC_LED_CONFIG_VERSION UINT32_C(1)

typedef uint32_t hap_esp32_ledc_led_active_level_t;

#define HAP_ESP32_LEDC_LED_ACTIVE_LOW UINT32_C(0)
#define HAP_ESP32_LEDC_LED_ACTIVE_HIGH UINT32_C(1)

typedef struct {
  uint32_t size;
  uint32_t version;
  const char *provider_id;
  int32_t gpio_num;
  uint32_t timer_num;
  uint32_t channel;
  hap_esp32_ledc_led_active_level_t active_level;
  uint32_t max_output;
} hap_esp32_ledc_led_config_t;

#define HAP_ESP32_LEDC_LED_CONFIG_INITIALIZER(provider_id_, gpio_num_)        \
  {(uint32_t)sizeof(hap_esp32_ledc_led_config_t),                             \
   HAP_ESP32_LEDC_LED_CONFIG_VERSION, (provider_id_), (gpio_num_),            \
   UINT32_C(0), UINT32_C(0), HAP_ESP32_LEDC_LED_ACTIVE_HIGH,                 \
   HAP_LED_VALUE_MAX}

/*
 * 一个实例独占配置中的 GPIO 和 LEDC Channel。Timer 频率与 duty 分辨率由
 * espressif/led_indicator Kconfig 统一配置；共享同一 Timer 的实例使用相同参数。
 * Framework 已将 brightness 合入 RGB，Provider 取 max(R,G,B) 作为单色强度。
 */
hap_status_t hap_esp32_bootstrap_ledc_led_create(
    hap_led_runtime_t *runtime, const hap_esp32_ledc_led_config_t *config,
    hap_led_t **out_led);

#ifdef __cplusplus
}
#endif

#endif
