#ifndef HAP_BOOTSTRAP_KWS_DETECTOR_H
#define HAP_BOOTSTRAP_KWS_DETECTOR_H

#include <hap/kws.h>
#include <hap_extension/kws/provider.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_KWS_DETECTOR_CONFIG_VERSION UINT32_C(1)
typedef struct {
  uint32_t size;
  uint32_t version;
  const hap_kws_detector_ops_t *operations;
  void *provider_context;
} hap_kws_detector_config_t;
#define HAP_KWS_DETECTOR_CONFIG_INITIALIZER(ops_, context_) \
  {(uint32_t)sizeof(hap_kws_detector_config_t), HAP_KWS_DETECTOR_CONFIG_VERSION, \
   (ops_), (context_)}
/*
 * 被动创建同步检测对象，复制 Ops/配置；Provider 自行配置词、模型及阈值，
 * Framework 不读取或限制这些配置。成功取得 Context 所有权，失败不取得，
 * 有效 out 置 NULL。Context 非空，Ops 全部必填，格式见 Detector SPI。
 * Listener 独占驱动其生命周期；Detector 不创建 Product Worker/Action Ingress。
 * Detector 与回调型 hap_kws_engine_t 是独立类型，不能转换或互相传入 Factory。
 * destroy 只接受未启动/已停止且未被 Listener 借用的对象；先销毁 Listener。
 * destroy 调用 Provider destroy，成功指针失效，失败保留对象供重试。
 * 开始调用 Provider destroy 后只允许重试 destroy，不得重新被 Listener 借用。
 */
hap_status_t hap_bootstrap_kws_detector_create(
    const hap_kws_detector_config_t *config, hap_kws_detector_t **out_detector);
hap_status_t hap_bootstrap_kws_detector_destroy(hap_kws_detector_t *detector);

#ifdef __cplusplus
}
#endif
#endif
