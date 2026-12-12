/*
 * Agent Audio Port SPI —— Extension 层：Agent 音频上行操作
 *
 * 定义 Agent Provider 的音频上行 Ops（send_audio / end_input）。
 */
#ifndef HAP_EXTENSION_PROVIDER_AGENT_AUDIO_H
#define HAP_EXTENSION_PROVIDER_AGENT_AUDIO_H

#include <stdint.h>

#include <hap/provider.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_AGENT_AUDIO_OPS_VERSION UINT32_C(1)
#define HAP_AGENT_AUDIO_CONFIG_VERSION UINT32_C(1)

/* Audio 是强类型 Agent Port，不代表预先穷举所有未来模态。 */
/* 发送一帧上行 Audio，并在返回前完成消费或深拷贝。 */
typedef hap_status_t (*hap_agent_audio_send_fn)(
    void *context, hap_agent_session_id_t session_id,
    const hap_audio_frame_t *frame, uint32_t timeout_ms);
/* 通知 Backend 结束指定 Session 的上行输入。 */
typedef hap_status_t (*hap_agent_audio_end_input_fn)(
    void *context, hap_agent_session_id_t session_id, uint32_t timeout_ms);

typedef struct {
  uint32_t size;
  uint32_t version;
  /* 发送上行 Audio。 */
  hap_agent_audio_send_fn send_audio;
  /* 结束上行输入。 */
  hap_agent_audio_end_input_fn end_input;
} hap_agent_audio_ops_t;

typedef struct {
  uint32_t size;
  uint32_t version;
  const hap_agent_audio_ops_t *operations;
  void *context;
  hap_audio_format_t uplink_format;
  hap_audio_format_t downlink_format;
} hap_agent_audio_config_t;

/*
 * 在 Provider start 前挂载一次 Audio Port。格式会被复制，并在该 Handle 生命周期内
 * 保持不变。
 */
hap_status_t hap_agent_provider_attach_audio(
    hap_agent_provider_t *provider, const hap_agent_audio_config_t *config);

/* 将下行 PCM 深拷贝到有界 Framework 回调 FIFO，并异步投递给 Product。 */
hap_status_t hap_agent_provider_ingress_audio(
    hap_agent_provider_t *provider, hap_agent_session_id_t session_id,
    const hap_audio_frame_t *frame);

#ifdef __cplusplus
}
#endif

#endif
