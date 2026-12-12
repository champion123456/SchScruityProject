/*
 * Input Action Bootstrap —— Composition 层：Action Catalog 创建与生命周期
 *
 * 创建 Product 动作目录（Action Catalog）并管理其生命周期。
 */
#ifndef HAP_BOOTSTRAP_INPUT_ACTION_H
#define HAP_BOOTSTRAP_INPUT_ACTION_H

#include <stdint.h>

#include <hap/error.h>
#include <hap/input/action.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_INPUT_ACTION_CONFIG_VERSION UINT32_C(1)

/*
 * Action Catalog 是 Product 语义的唯一事实源，与具体 Button Gesture Mapping
 * 无关。descriptors 及其中的 action_id 在 create 返回前由 Framework 深拷贝。
 */
typedef struct {
  uint32_t size;
  uint32_t version;
  const hap_input_action_descriptor_t *descriptors;
  uint32_t descriptor_count;
} hap_input_action_config_t;

#define HAP_INPUT_ACTION_CONFIG_INITIALIZER(descriptors_, count_)             \
  {(uint32_t)sizeof(hap_input_action_config_t),                                \
   HAP_INPUT_ACTION_CONFIG_VERSION, (descriptors_), (count_)}

/*
 * Composition 是唯一 Owner。create 只建立 Catalog；必须先 set_handler 再 start。
 * start 支持 CREATED/STOPPED -> RUNNING。stop 必须在 Input Runtime 已停止并形成
 * 回调屏障后调用。destroy 只接受 CREATED 或 STOPPED，且所有 Mapper/Ingress 必须
 * 已先销毁。
 */
hap_status_t hap_bootstrap_input_action_create(
    const hap_input_action_config_t *config,
    hap_input_action_t **out_action);
hap_status_t hap_bootstrap_input_action_start(hap_input_action_t *action);
hap_status_t hap_bootstrap_input_action_stop(hap_input_action_t *action);
hap_status_t hap_bootstrap_input_action_destroy(hap_input_action_t *action);

#ifdef __cplusplus
}
#endif

#endif
