/*
 * ESP32 PWM RGB LED —— 平台 Bootstrap 层：LEDC PWM RGB LED Provider
 *
 * 通过 espressif/led_indicator 的 RGB Device 实现 LED Provider SPI。
 */
#ifndef HAP_ESP32_BOOTSTRAP_OUTPUT_PWM_RGB_LED_H
#define HAP_ESP32_BOOTSTRAP_OUTPUT_PWM_RGB_LED_H

#include <stdint.h>

#include <hap/error.h>
#include <hap/output/led/led.h>
#include <hap_bootstrap/output/led/led_runtime.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_ESP32_PWM_RGB_LED_CONFIG_VERSION UINT32_C(1)
#define HAP_ESP32_PWM_RGB_LED_DEFAULT_FREQUENCY_HZ UINT32_C(5000)

typedef uint32_t hap_esp32_pwm_rgb_led_polarity_t;

#define HAP_ESP32_PWM_RGB_LED_COMMON_CATHODE UINT32_C(1)
#define HAP_ESP32_PWM_RGB_LED_COMMON_ANODE UINT32_C(2)

typedef struct {
  uint32_t size;
  uint32_t version;
  const char *provider_id;
  int32_t red_gpio_num;
  int32_t green_gpio_num;
  int32_t blue_gpio_num;
  uint32_t timer_num;
  uint32_t red_channel;
  uint32_t green_channel;
  uint32_t blue_channel;
  uint32_t frequency_hz;
  hap_esp32_pwm_rgb_led_polarity_t polarity;
  uint32_t max_output;
} hap_esp32_pwm_rgb_led_config_t;

#define HAP_ESP32_PWM_RGB_LED_CONFIG_INITIALIZER(                             \
    provider_id_, red_gpio_, green_gpio_, blue_gpio_)                         \
  {(uint32_t)sizeof(hap_esp32_pwm_rgb_led_config_t),                          \
   HAP_ESP32_PWM_RGB_LED_CONFIG_VERSION, (provider_id_), (red_gpio_),         \
   (green_gpio_), (blue_gpio_), UINT32_C(0), UINT32_C(0), UINT32_C(1),        \
   UINT32_C(2), HAP_ESP32_PWM_RGB_LED_DEFAULT_FREQUENCY_HZ,                   \
   HAP_ESP32_PWM_RGB_LED_COMMON_CATHODE, HAP_LED_VALUE_MAX}

/*
 * 使用三路 LEDC 连接普通 RGB 灯。一个实例独占配置中的 Timer 和三个 Channel；
 * 多实例必须由 Composition 分配互不冲突的资源。LEDC speed mode、duty 分辨率
 * 和频率由 espressif/led_indicator Kconfig 统一配置；frequency_hz 必须与该
 * Kconfig 频率一致。支持共阴与共阳接法，max_output 范围为
 * 1～HAP_LED_VALUE_MAX。
 */
hap_status_t hap_esp32_bootstrap_pwm_rgb_led_create(
    hap_led_runtime_t *runtime,
    const hap_esp32_pwm_rgb_led_config_t *config, hap_led_t **out_led);

#ifdef __cplusplus
}
#endif

#endif
