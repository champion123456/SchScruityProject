/*
 * ESP32 GPIO Edge Input —— 平台 Bootstrap 层：GPIO 边沿检测输入
 *
 * 基于 ESP-IDF GPIO 中断提供边沿检测输入，用于低层硬件事件
 * 捕获（如外部中断、信号检测）。不经过 Input Runtime，适用
 * 于非产品语义的硬件级事件。
 */
#ifndef HAP_ESP32_BOOTSTRAP_INPUT_GPIO_EDGE_H
#define HAP_ESP32_BOOTSTRAP_INPUT_GPIO_EDGE_H

#include <stdint.h>

#include <hap/error.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_ESP32_GPIO_EDGE_INPUT_CONFIG_VERSION UINT32_C(1)
#define HAP_ESP32_GPIO_EDGE_EVENT_VERSION UINT32_C(1)

typedef struct hap_esp32_gpio_edge_input hap_esp32_gpio_edge_input_t;

typedef struct {
  uint32_t size;
  uint32_t version;
  uint32_t level;
  uint64_t sequence;
  uint64_t timestamp_us;
  uint32_t dropped_before;
} hap_esp32_gpio_edge_event_t;

typedef void (*hap_esp32_gpio_edge_callback_t)(
    void *user_data, const hap_esp32_gpio_edge_event_t *event);

typedef struct {
  uint32_t size;
  uint32_t version;
  int32_t gpio_num;
  uint32_t pull_up;
  uint32_t pull_down;
  hap_esp32_gpio_edge_callback_t callback;
  void *user_data;
} hap_esp32_gpio_edge_input_config_t;

/* create() configures a passive GPIO object. start() activates both-edge
 * delivery only after downstream Product handling is ready. Event data is
 * borrowed only for the callback duration and Product code must return
 * promptly. stop() is the callback barrier and is retryable on failure;
 * destroy() accepts only a never-started or successfully stopped object. */
hap_status_t hap_esp32_bootstrap_gpio_edge_input_create(
    const hap_esp32_gpio_edge_input_config_t *config,
    hap_esp32_gpio_edge_input_t **out_input);
hap_status_t hap_esp32_bootstrap_gpio_edge_input_start(
    hap_esp32_gpio_edge_input_t *input);
hap_status_t hap_esp32_bootstrap_gpio_edge_input_stop(
    hap_esp32_gpio_edge_input_t *input);
hap_status_t hap_esp32_bootstrap_gpio_edge_input_destroy(
    hap_esp32_gpio_edge_input_t *input);

#ifdef __cplusplus
}
#endif

#endif
