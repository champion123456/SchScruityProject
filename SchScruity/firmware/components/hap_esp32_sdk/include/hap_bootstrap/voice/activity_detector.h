/* Voice Activity Detector Bootstrap —— Composition 装配同步检测对象。 */
#ifndef HAP_BOOTSTRAP_VOICE_ACTIVITY_DETECTOR_H
#define HAP_BOOTSTRAP_VOICE_ACTIVITY_DETECTOR_H

#include <hap/voice/activity_detector.h>
#include <hap_extension/voice/activity_detector.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_VOICE_ACTIVITY_DETECTOR_CONFIG_VERSION UINT32_C(1)
typedef struct {
  uint32_t size;
  uint32_t version;
  const hap_voice_activity_detector_ops_t *operations;
  void *provider_context;
} hap_voice_activity_detector_config_t;
#define HAP_VOICE_ACTIVITY_DETECTOR_CONFIG_INITIALIZER(ops_, context_)   {(uint32_t)sizeof(hap_voice_activity_detector_config_t),    HAP_VOICE_ACTIVITY_DETECTOR_CONFIG_VERSION, (ops_), (context_)}
/* 被动创建，复制 Ops/配置，成功后取得非 NULL Context 的所有权；失败不取得，
 * 有效 out 置 NULL。VoiceSession 独占借用 Detector，串行 reset/process；不得
 * 同时连接多个 Session。Detector 不占用采集资源，也不创建任务。
 */
hap_status_t hap_bootstrap_voice_activity_detector_create(
    const hap_voice_activity_detector_config_t *config,
    hap_voice_activity_detector_t **out_detector);
/* 先销毁借用它的 Session；仍被借用时返回 INVALID_STATE。调用 Provider destroy
 * 成功后指针失效；失败保留供重试。销毁开始后只允许重试 destroy。
 */
hap_status_t hap_bootstrap_voice_activity_detector_destroy(
    hap_voice_activity_detector_t *detector);

#ifdef __cplusplus
}
#endif
#endif
