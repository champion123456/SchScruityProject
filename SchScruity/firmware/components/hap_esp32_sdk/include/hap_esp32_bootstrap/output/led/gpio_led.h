/*
 * ESP32 GPIO LED —— 平台 Bootstrap 层：单 GPIO LED Provider
 *
 * 通过 espressif/led_indicator 的 GPIO Device 实现 LED Provider SPI。
 */
#ifndef HAP_ESP32_BOOTSTRAP_OUTPUT_GPIO_LED_H
#define HAP_ESP32_BOOTSTRAP_OUTPUT_GPIO_LED_H

#include <stdint.h>

#include <hap/error.h>
#include <hap/output/led/led.h>
#include <hap_bootstrap/output/led/led_runtime.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_ESP32_GPIO_LED_CONFIG_VERSION UINT32_C(1)

typedef uint32_t hap_esp32_gpio_led_active_level_t;

#define HAP_ESP32_GPIO_LED_ACTIVE_LOW UINT32_C(0)
#define HAP_ESP32_GPIO_LED_ACTIVE_HIGH UINT32_C(1)

typedef struct {
  uint32_t size;
  uint32_t version;
  const char *provider_id;
  int32_t gpio_num;
  hap_esp32_gpio_led_active_level_t active_level;
} hap_esp32_gpio_led_config_t;

#define HAP_ESP32_GPIO_LED_CONFIG_INITIALIZER(provider_id_, gpio_num_)        \
  {(uint32_t)sizeof(hap_esp32_gpio_led_config_t),                             \
   HAP_ESP32_GPIO_LED_CONFIG_VERSION, (provider_id_), (gpio_num_),            \
   HAP_ESP32_GPIO_LED_ACTIVE_HIGH}

/*
 * 单路 GPIO 只能表达数字开关：最终 RGB 帧任一通道非零即点亮，不能提供连续
 * 亮度或颜色。需要完整 RGB/亮度语义时应选择 PWM RGB 或 WS2812 Provider。
 * create 只分配 Context；官方 Device 在 start 创建，并在 stop 删除和释放 GPIO。
 */
hap_status_t hap_esp32_bootstrap_gpio_led_create(
    hap_led_runtime_t *runtime, const hap_esp32_gpio_led_config_t *config,
    hap_led_t **out_led);

#ifdef __cplusplus
}
#endif

#endif
