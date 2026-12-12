/*
 * LED Runtime Bootstrap —— Composition 层：LED 域执行器
 *
 * 创建并管理 LED 子系统的共享串行任务。一个 Runtime 串行驱动多个 LED。
 */
#ifndef HAP_BOOTSTRAP_OUTPUT_LED_RUNTIME_H
#define HAP_BOOTSTRAP_OUTPUT_LED_RUNTIME_H

#include <stdint.h>

#include <hap/error.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_LED_RUNTIME_CONFIG_VERSION UINT32_C(1)

typedef struct hap_led_runtime hap_led_runtime_t;

typedef struct {
  uint32_t size;
  uint32_t version;
  uint32_t queue_capacity;
  /*
   * 0 表示使用 Platform 验证默认：Platform 实现必须保证该默认承载得起 Device
   * Adapter 回调调用链（HAP 自带的 POSIX 与 ESP32 OSAL 均满足）。Product
   * 按真机高水位显式配置并保留安全余量仍是首选。
   */
  uint32_t task_stack_size_bytes;
  uint32_t frame_timeout_ms; /* 生命周期和自动闪烁写帧的有限超时 */
} hap_led_runtime_config_t;

#define HAP_LED_RUNTIME_CONFIG_INITIALIZER(queue_capacity_, stack_bytes_,     \
                                           frame_timeout_ms_)                  \
  {(uint32_t)sizeof(hap_led_runtime_config_t),                                \
   HAP_LED_RUNTIME_CONFIG_VERSION, (queue_capacity_), (stack_bytes_),         \
   (frame_timeout_ms_)}

/*
 * 一个 Runtime 串行驱动多个 LED 实例。start 后才可 activate LED；stop 前所有
 * LED 必须先 quiesce。destroy 要求所有借用它的 LED 已经销毁。
 */
hap_status_t
hap_bootstrap_led_runtime_create(const hap_led_runtime_config_t *config,
                                 hap_led_runtime_t **out_runtime);
hap_status_t hap_bootstrap_led_runtime_start(hap_led_runtime_t *runtime);
hap_status_t hap_bootstrap_led_runtime_stop(hap_led_runtime_t *runtime);
hap_status_t hap_bootstrap_led_runtime_destroy(hap_led_runtime_t *runtime);

#ifdef __cplusplus
}
#endif

#endif
