/*
 * Action Ingress Bootstrap —— Composition 层：外部 Source 接入 Action 流水线
 *
 * 创建 Ingress 端点，使外部低频语义 Source（如 KWS、Agent Text
 * Command）能通过统一入口提交 Action。
 */
#ifndef HAP_BOOTSTRAP_INPUT_ACTION_INGRESS_H
#define HAP_BOOTSTRAP_INPUT_ACTION_INGRESS_H

#include <stdint.h>

#include <hap/error.h>
#include <hap/input/action.h>
#include <hap_bootstrap/input/runtime.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_INPUT_ACTION_INGRESS_CONFIG_VERSION UINT32_C(1)

typedef struct {
  uint32_t size;
  uint32_t version;
  const char *source_capability_id;
} hap_input_action_ingress_config_t;

#define HAP_INPUT_ACTION_INGRESS_CONFIG_INITIALIZER(source_capability_id_)    \
  {(uint32_t)sizeof(hap_input_action_ingress_config_t),                        \
   HAP_INPUT_ACTION_INGRESS_CONFIG_VERSION, (source_capability_id_)}

/*
 * Ingress 借用 Runtime 和 Action Sink，不创建 Queue/Task。所有可能调用 submit 的
 * Source 必须先停止，随后 stop Runtime 排空已接管 Action，最后才能 destroy
 * Ingress。Runtime 和 Action Sink 必须比 Ingress 活得更久。
 */
hap_status_t hap_bootstrap_input_action_ingress_create(
    hap_input_runtime_t *runtime, hap_input_action_t *action,
    const hap_input_action_ingress_config_t *config,
    hap_input_action_ingress_t **out_ingress);
hap_status_t hap_bootstrap_input_action_ingress_destroy(
    hap_input_action_ingress_t *ingress);

#ifdef __cplusplus
}
#endif

#endif
