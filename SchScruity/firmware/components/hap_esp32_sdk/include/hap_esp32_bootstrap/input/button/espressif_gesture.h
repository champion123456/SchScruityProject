#ifndef HAP_ESP32_BOOTSTRAP_INPUT_BUTTON_ESPRESSIF_GESTURE_H
#define HAP_ESP32_BOOTSTRAP_INPUT_BUTTON_ESPRESSIF_GESTURE_H

/*
 * 基于官方 espressif/button 组件的 ESP32 ButtonGesture Provider 构造接口。
 * ESP32 Composition 可用本实现连接 Board Descriptor 中的 GPIO Button。
 * 其他硬件实现通过同一个 Framework Gesture Provider SPI 接入。
 * 本文件不面向 Product Behavior，也不暴露 button_handle_t。
 */

#include <stdint.h>

#include <hap/error.h>
#include <hap/input/button/gesture.h>
#include <hap_bootstrap/input/action_mapper.h>
#include <hap_bootstrap/input/runtime.h>
#include <hap_esp32_extension/board.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_ESPRESSIF_BUTTON_GESTURE_POLICY_VERSION UINT32_C(1)
#define HAP_ESPRESSIF_BUTTON_GESTURE_CONFIG_VERSION UINT32_C(1)

typedef struct {
  uint32_t size;
  uint32_t version;
  const char *binding_id; /* Board Descriptor 中的物理资源 ID */
  const char *button_id;  /* Product 使用的逻辑 ID；create 时复制 */
  uint32_t enable_power_save; /* 1=启用官方 Button 的省电/唤醒模式 */
  uint32_t short_press_time_ms; /* 连击等待窗口，必须小于 long_press */
  uint32_t long_press_time_ms;  /* 长按开始阈值 */
  uint32_t multiple_click_count; /* 0=不产生多击；否则必须 >=3 */
} hap_espressif_button_gesture_policy_t;

#define HAP_ESPRESSIF_BUTTON_GESTURE_POLICY_INITIALIZER_EX(                  \
    binding_id_, button_id_, enable_power_save_, short_ms_, long_ms_,        \
    multiple_click_count_)                                                   \
  {(uint32_t)sizeof(hap_espressif_button_gesture_policy_t),                  \
   HAP_ESPRESSIF_BUTTON_GESTURE_POLICY_VERSION, (binding_id_), (button_id_), \
   (enable_power_save_), (short_ms_), (long_ms_), (multiple_click_count_)}

/* 常用安全默认值：不启用省电唤醒，也不产生多击手势。 */
#define HAP_ESPRESSIF_BUTTON_GESTURE_POLICY_INITIALIZER(                     \
    binding_id_, button_id_, short_ms_, long_ms_)                           \
  HAP_ESPRESSIF_BUTTON_GESTURE_POLICY_INITIALIZER_EX(                        \
      (binding_id_), (button_id_), UINT32_C(0), (short_ms_), (long_ms_),     \
      UINT32_C(0))

typedef struct {
  uint32_t size;
  uint32_t version;
  const hap_espressif_button_gesture_policy_t *policies;
  uint32_t policy_count;
  uint32_t pending_event_capacity; /* 厂商回调到 Input Runtime 的固定槽位数 */
  uint32_t quiesce_timeout_ms; /* 注销厂商回调的最长等待；0 使用 1000ms */
} hap_espressif_button_gesture_config_t;

#define HAP_ESPRESSIF_BUTTON_GESTURE_CONFIG_INITIALIZER(                    \
    policies_, policy_count_, pending_capacity_)                            \
  {(uint32_t)sizeof(hap_espressif_button_gesture_config_t),                   \
   HAP_ESPRESSIF_BUTTON_GESTURE_CONFIG_VERSION, (policies_), (policy_count_), \
   (pending_capacity_), UINT32_C(0)}

/*
 * create 只复制配置和分配固定事件槽，不访问 GPIO。真正的官方 Button handle
 * 在统一 Gesture activate 阶段创建，在 quiesce/stop 阶段注销并删除。
 */
hap_status_t hap_esp32_bootstrap_espressif_button_gesture_create(
    hap_input_runtime_t *runtime, hap_input_action_mapper_t *mapper,
    const hap_esp32_board_descriptor_t *board,
    const hap_espressif_button_gesture_config_t *config,
    hap_button_gesture_t **out_gesture);

#ifdef __cplusplus
}
#endif

#endif
