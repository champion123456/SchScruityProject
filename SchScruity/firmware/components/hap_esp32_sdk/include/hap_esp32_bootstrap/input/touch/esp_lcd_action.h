#ifndef HAP_ESP32_BOOTSTRAP_INPUT_TOUCH_ESP_LCD_ACTION_H
#define HAP_ESP32_BOOTSTRAP_INPUT_TOUCH_ESP_LCD_ACTION_H

#include <stdint.h>

#include <esp_lcd_touch.h>

#include <hap/error.h>
#include <hap/input/action.h>
#include <hap_bootstrap/input/runtime.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_ESP32_ESP_LCD_TOUCH_ACTION_REGION_VERSION UINT32_C(1)
#define HAP_ESP32_ESP_LCD_TOUCH_ACTION_CONFIG_VERSION UINT32_C(1)

typedef struct {
  uint32_t size;
  uint32_t version;
  const char *action_id;
  uint32_t x;
  uint32_t y;
  uint32_t width;
  uint32_t height;
} hap_esp32_esp_lcd_touch_action_region_t;

#define HAP_ESP32_ESP_LCD_TOUCH_ACTION_REGION_INITIALIZER(                   \
    action_id_, x_, y_, width_, height_)                                     \
  {(uint32_t)sizeof(hap_esp32_esp_lcd_touch_action_region_t),                \
   HAP_ESP32_ESP_LCD_TOUCH_ACTION_REGION_VERSION, (action_id_), (x_), (y_),  \
   (width_), (height_)}

typedef struct {
  uint32_t size;
  uint32_t version;
  const char *source_capability_id;
  esp_lcd_touch_handle_t touch_handle;
  uint32_t panel_width;
  uint32_t panel_height;
  const hap_esp32_esp_lcd_touch_action_region_t *regions;
  uint32_t region_count;
  uint32_t poll_interval_ms;
  uint32_t task_stack_size_bytes;
  uint32_t task_priority;
} hap_esp32_esp_lcd_touch_action_config_t;

#define HAP_ESP32_ESP_LCD_TOUCH_ACTION_CONFIG_INITIALIZER(                   \
    source_id_, touch_handle_, panel_width_, panel_height_, regions_,        \
    region_count_)                                                           \
  {(uint32_t)sizeof(hap_esp32_esp_lcd_touch_action_config_t),                \
   HAP_ESP32_ESP_LCD_TOUCH_ACTION_CONFIG_VERSION, (source_id_),              \
   (touch_handle_), (panel_width_), (panel_height_), (regions_),             \
   (region_count_), UINT32_C(20), UINT32_C(4096), UINT32_C(5)}

typedef struct hap_esp32_esp_lcd_touch_action
    hap_esp32_esp_lcd_touch_action_t;

/*
 * 把官方 esp_lcd_touch Handle 的单点按下/抬起映射为现有 Product Action。
 * Adapter 不创建第二套输入队列：内部只持有一个 ActionIngress，命中区域后提交
 * TRIGGERED，最终仍由调用方提供的共享 Input Runtime 串行执行 Product Handler。
 *
 * Composition 创建并拥有 CST816S 等具体 Controller Handle，本 Adapter 只借用；
 * stop/destroy Adapter 后，Composition 才能删除 Touch Handle、Panel IO 和 I2C Bus。
 * 区域之间不得重叠，触点必须在同一区域内按下并抬起才触发一次动作，滑出区域会
 * 取消本次触发。
 *
 * 默认模式按 poll_interval_ms 轮询，适用于可随时响应读取的 Controller。对于
 * CST816S 这类仅在触摸中断后短暂响应 I2C 的 Controller，Composition 必须在
 * create 后、start 前调用 enable_interrupt_mode。该模式复用 Controller 的 IRQ，
 * 只在中断到达后读取一次，并把一次触摸事件映射为一个 TRIGGERED；Adapter 在
 * destroy 时解除其注册的中断回调。启用后调用方不得再注册第二个触摸中断回调。
 *
 * 生命周期：create -> start -> activate -> quiesce -> stop -> destroy。
 */
hap_status_t hap_esp32_bootstrap_esp_lcd_touch_action_create(
    hap_input_runtime_t *runtime, hap_input_action_t *action,
    const hap_esp32_esp_lcd_touch_action_config_t *config,
    hap_esp32_esp_lcd_touch_action_t **out_touch_action);
hap_status_t hap_esp32_bootstrap_esp_lcd_touch_action_enable_interrupt_mode(
    hap_esp32_esp_lcd_touch_action_t *touch_action);
hap_status_t hap_esp32_bootstrap_esp_lcd_touch_action_start(
    hap_esp32_esp_lcd_touch_action_t *touch_action);
hap_status_t hap_esp32_bootstrap_esp_lcd_touch_action_activate(
    hap_esp32_esp_lcd_touch_action_t *touch_action);
hap_status_t hap_esp32_bootstrap_esp_lcd_touch_action_quiesce(
    hap_esp32_esp_lcd_touch_action_t *touch_action);
hap_status_t hap_esp32_bootstrap_esp_lcd_touch_action_stop(
    hap_esp32_esp_lcd_touch_action_t *touch_action);
hap_status_t hap_esp32_bootstrap_esp_lcd_touch_action_destroy(
    hap_esp32_esp_lcd_touch_action_t *touch_action);

#ifdef __cplusplus
}
#endif

#endif
