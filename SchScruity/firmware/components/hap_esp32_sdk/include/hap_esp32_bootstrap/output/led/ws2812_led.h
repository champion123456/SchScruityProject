/*
 * ESP32 WS2812 LED —— 平台 Bootstrap 层：WS2812 可寻址 LED Provider
 *
 * 通过 espressif/led_indicator 的 Strips Device 和官方 led_strip RMT Backend
 * 实现 LED Provider SPI，适用于单像素 WS2812 兼容 RGB LED。
 */
#ifndef HAP_ESP32_BOOTSTRAP_OUTPUT_WS2812_LED_H
#define HAP_ESP32_BOOTSTRAP_OUTPUT_WS2812_LED_H

#include <stdint.h>

#include <hap/error.h>
#include <hap/output/led/led.h>
#include <hap_bootstrap/output/led/led_runtime.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_ESP32_WS2812_LED_CONFIG_VERSION UINT32_C(1)

typedef uint32_t hap_esp32_ws2812_color_order_t;

#define HAP_ESP32_WS2812_COLOR_ORDER_RGB UINT32_C(1)
#define HAP_ESP32_WS2812_COLOR_ORDER_GRB UINT32_C(2)

typedef struct {
  uint32_t size;
  uint32_t version;
  const char *provider_id; /* 每个物理灯必须唯一，例如 led.status。 */
  int32_t gpio_num;
  hap_esp32_ws2812_color_order_t color_order;
  uint32_t max_output; /* 物理输出上限，范围 1～HAP_LED_VALUE_MAX。 */
} hap_esp32_ws2812_led_config_t;

#define HAP_ESP32_WS2812_LED_CONFIG_INITIALIZER(provider_id_, gpio_num_)      \
  {(uint32_t)sizeof(hap_esp32_ws2812_led_config_t),                           \
   HAP_ESP32_WS2812_LED_CONFIG_VERSION, (provider_id_), (gpio_num_),          \
   HAP_ESP32_WS2812_COLOR_ORDER_GRB, HAP_LED_VALUE_MAX}

/*
 * create 只分配 Provider Context，不占用 GPIO/RMT。官方 Device 在 start 创建，
 * stop 时删除。每次创建一个单像素实例；多个灯使用不同 provider_id 和 gpio_num，
 * 并共享 LED Runtime。
 */
hap_status_t hap_esp32_bootstrap_ws2812_led_create(
    hap_led_runtime_t *runtime,
    const hap_esp32_ws2812_led_config_t *config, hap_led_t **out_led);

#ifdef __cplusplus
}
#endif

#endif
