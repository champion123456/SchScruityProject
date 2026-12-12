#ifndef HAP_ESP32_BOOTSTRAP_INPUT_KNOB_ESPRESSIF_ACTION_H
#define HAP_ESP32_BOOTSTRAP_INPUT_KNOB_ESPRESSIF_ACTION_H

/*
 * 基于官方 espressif/knob 组件的 ESP32 低速旋钮 Action Adapter。
 * ESP32 Composition 用本接口把离散左右旋事件接入 Product Action 流程。
 */

#include <stdint.h>

#include <hap/error.h>
#include <hap/input/action.h>
#include <hap_bootstrap/input/runtime.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_ESP32_KNOB_ACTION_BINDING_VERSION UINT32_C(1)
#define HAP_ESP32_KNOB_ACTION_CONFIG_VERSION UINT32_C(1)

typedef struct {
  uint32_t size;
  uint32_t version;
  const char *knob_id; /* 旋钮逻辑 ID；create 返回前由 Adapter 深拷贝 */
  int32_t gpio_encoder_a;
  int32_t gpio_encoder_b;
  uint32_t reverse_direction; /* 1=反转官方组件识别的左右方向 */
  uint32_t enable_power_save; /* 1=启用官方 GPIO 唤醒省电模式 */
  const char *left_action_id;  /* 必须存在且支持 TRIGGERED */
  const char *right_action_id; /* 必须存在且支持 TRIGGERED */
} hap_esp32_knob_action_binding_t;

#define HAP_ESP32_KNOB_ACTION_BINDING_INITIALIZER(                           \
    knob_id_, gpio_a_, gpio_b_, reverse_, power_save_, left_action_id_,     \
    right_action_id_)                                                        \
  {(uint32_t)sizeof(hap_esp32_knob_action_binding_t),                         \
   HAP_ESP32_KNOB_ACTION_BINDING_VERSION, (knob_id_), (gpio_a_), (gpio_b_),  \
   (reverse_), (power_save_), (left_action_id_), (right_action_id_)}

typedef struct {
  uint32_t size;
  uint32_t version;
  const hap_esp32_knob_action_binding_t *bindings;
  uint32_t binding_count;
  /* 等待 esp_timer Task 完成生命周期控制操作的上限；0 使用 1000ms。 */
  uint32_t quiesce_timeout_ms;
} hap_esp32_knob_action_config_t;

#define HAP_ESP32_KNOB_ACTION_CONFIG_INITIALIZER(bindings_, binding_count_)  \
  {(uint32_t)sizeof(hap_esp32_knob_action_config_t),                          \
   HAP_ESP32_KNOB_ACTION_CONFIG_VERSION, (bindings_), (binding_count_),       \
   UINT32_C(0)}

typedef struct hap_esp32_knob_action hap_esp32_knob_action_t;

/*
 * Adapter 借用 Runtime 和 Action Catalog，并在内部持有一个 ActionIngress。
 * create 校验并复制全部配置、分配控制资源，但不访问 GPIO；activate 才创建
 * 官方 Knob Handle 并占用配置的 A/B GPIO。所有 binding 的 knob_id 和 GPIO
 * 必须分别唯一，左右 Action 必须已在 Catalog 声明为 TRIGGERED。
 *
 * 生命周期为 create -> start -> activate -> quiesce -> stop -> destroy。
 * start 也允许从 STOPPED 重入；stop 成功后可再次 start/activate。quiesce
 * 成功构成官方回调屏障，stop 删除 Handle 并释放 GPIO。destroy 只接受
 * CREATED 或 STOPPED，且 Input Runtime 必须已停止；Runtime 和 Action Catalog
 * 必须比 Adapter 存活更久。Composition 必须串行调用生命周期函数。
 *
 * Adapter 只管理自己创建的 Handle，不调用影响进程内全部官方旋钮的
 * iot_knob_stop()/iot_knob_resume()。同一物理 GPIO 不能再由 Button、LED、
 * 其他 Knob Adapter 或 Product 直接初始化。
 */
hap_status_t hap_esp32_bootstrap_knob_action_create(
    hap_input_runtime_t *runtime, hap_input_action_t *action,
    const hap_esp32_knob_action_config_t *config,
    hap_esp32_knob_action_t **out_knob);
hap_status_t
hap_esp32_bootstrap_knob_action_start(hap_esp32_knob_action_t *knob);
hap_status_t
hap_esp32_bootstrap_knob_action_activate(hap_esp32_knob_action_t *knob);
hap_status_t
hap_esp32_bootstrap_knob_action_quiesce(hap_esp32_knob_action_t *knob);
hap_status_t
hap_esp32_bootstrap_knob_action_stop(hap_esp32_knob_action_t *knob);
hap_status_t
hap_esp32_bootstrap_knob_action_destroy(hap_esp32_knob_action_t *knob);

#ifdef __cplusplus
}
#endif

#endif
