/*
 * Agent Text Port SPI —— Extension 层：Agent 文本发送操作
 *
 * 定义 Agent Provider 的文本发送 Ops（send_text）。
 */
#ifndef HAP_EXTENSION_PROVIDER_AGENT_TEXT_H
#define HAP_EXTENSION_PROVIDER_AGENT_TEXT_H

#include <stdint.h>

#include <hap/provider.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_AGENT_TEXT_OPS_VERSION UINT32_C(1)
#define HAP_AGENT_TEXT_CONFIG_VERSION UINT32_C(1)

typedef hap_status_t (*hap_agent_text_send_fn)(
    void *context, hap_agent_session_id_t session_id,
    const hap_agent_text_t *text, uint32_t timeout_ms);

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_agent_text_send_fn send_text;
  /* Optional session-creating text request; no separate audio input/end_input.
   * Called with an already reserved Framework session ID. Older size tables
   * omit this field and retain their original send_text behavior. */
  hap_agent_text_send_fn begin_text;
} hap_agent_text_ops_t;

typedef struct {
  uint32_t size;
  uint32_t version;
  const hap_agent_text_ops_t *operations;
  void *context;
} hap_agent_text_config_t;

/* Attach exactly once before start. Framework copies the operation table. */
hap_status_t hap_agent_provider_attach_text(
    hap_agent_provider_t *provider, const hap_agent_text_config_t *config);

/*
 * Submits one complete UTF-8 message. Framework validates and deep-copies the
 * payload into the same bounded FIFO used by Agent Event and Audio callbacks.
 * HAP_AGENT_SESSION_ID_INVALID denotes connection scope; nonzero generations
 * are fenced by the active Session. Backend/vendor threads never call Product
 * callbacks directly.
 */
hap_status_t hap_agent_provider_ingress_text(
    hap_agent_provider_t *provider, hap_agent_session_id_t session_id,
    const hap_agent_text_t *text);

#ifdef __cplusplus
}
#endif

#endif
