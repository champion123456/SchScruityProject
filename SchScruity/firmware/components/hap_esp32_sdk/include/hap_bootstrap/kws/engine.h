/*
 * KWS Engine Bootstrap —— Composition 层：唤醒检测引擎创建与销毁
 *
 * 使用 Provider Ops、Provider Context 和 Action Ingress 创建 KWS Engine。
 */
#ifndef HAP_BOOTSTRAP_KWS_ENGINE_H
#define HAP_BOOTSTRAP_KWS_ENGINE_H

#include <stdint.h>

#include <hap/input/action.h>
#include <hap/kws.h>
#include <hap_extension/kws/provider.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_KWS_ENGINE_CONFIG_VERSION UINT32_C(1)

typedef struct {
  uint32_t size;
  uint32_t version;
  const hap_kws_provider_ops_t *provider_ops;
  void *provider_context;
  hap_input_action_ingress_t *action_ingress;
} hap_kws_engine_config_t;

#define HAP_KWS_ENGINE_CONFIG_INITIALIZER(ops_, context_, ingress_)            \
  {(uint32_t)sizeof(hap_kws_engine_config_t), HAP_KWS_ENGINE_CONFIG_VERSION,   \
   (ops_), (context_), (ingress_)}

/*
 * create 成功后，Engine 拥有 provider_context，并借用 Action Ingress。所有 KWS
 * Source 停止且 Engine 销毁前，Action Ingress 必须持续有效。
 */
/* 使用 Provider Ops、Provider Context 和 Action Ingress 创建 KWS Engine。 */
hap_status_t hap_bootstrap_kws_engine_create(
    const hap_kws_engine_config_t *config, hap_kws_engine_t **out_engine);
/* 销毁已停止的 KWS Engine，并通过 Provider Ops 释放 provider_context。 */
hap_status_t hap_bootstrap_kws_engine_destroy(hap_kws_engine_t *engine);

#ifdef __cplusplus
}
#endif

#endif
