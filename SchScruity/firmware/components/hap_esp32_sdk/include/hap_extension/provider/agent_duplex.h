/* Optional continuous response Port for an Agent Provider Backend. */
#ifndef HAP_EXTENSION_PROVIDER_AGENT_DUPLEX_H
#define HAP_EXTENSION_PROVIDER_AGENT_DUPLEX_H

#include <hap/provider_duplex.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_AGENT_DUPLEX_OPS_VERSION UINT32_C(1)
#define HAP_AGENT_DUPLEX_CONFIG_VERSION UINT32_C(1)

typedef hap_status_t (*hap_agent_duplex_complete_response_fn)(
    void *context, hap_agent_session_id_t session_id,
    hap_agent_response_id_t response_id, uint32_t timeout_ms);

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_agent_duplex_complete_response_fn complete_response;
} hap_agent_duplex_ops_t;

typedef struct {
  uint32_t size;
  uint32_t version;
  const hap_agent_duplex_ops_t *operations;
  void *context;
} hap_agent_duplex_config_t;

/*
 * Attach once while CREATED, after attaching Audio. Operations are copied;
 * context is borrowed and must outlive the Provider. Reuses its existing
 * Backend start/activate/quiesce/stop/destroy, Session begin/interrupt and
 * Audio send operations. begin_session(DUPLEX) starts continuous input once;
 * neither input endpoints nor response completion may stop/restart capture.
 * interrupt terminates the entire continuous session. Backend quiesce must
 * also stop every source of duplex ingress before releasing its context.
 *
 * Backend owns wire ordering and maps raw events/data to response IDs BEFORE
 * any asynchronous buffering. A single serialized response boundary must
 * discard old downstream bytes/decoder state without clearing upstream data.
 * Do not relabel a delayed untagged vendor callback with the latest ID.
 */
hap_status_t hap_agent_provider_attach_duplex(
    hap_agent_provider_t *provider, const hap_agent_duplex_config_t *config);

/*
 * Deep-copy into the same bounded Provider FIFO. RESPONSE_STARTED opens a new
 * monotonically increasing ID; stale IDs are ignored. INPUT_STARTED fences
 * old reply callbacks at ingress. Duplicate/out-of-order EOS is rejected.
 * COMPLETED is Framework-owned and cannot be submitted here. On a failed
 * control ingress the Backend must terminate the session, rather than
 * continue with an unannounced boundary. Audio/text failures must retain the
 * original payload for retry or terminate; never silently drop accepted data.
 */
hap_status_t hap_agent_provider_ingress_duplex_event(
    hap_agent_provider_t *provider, const hap_agent_duplex_event_t *event);
hap_status_t hap_agent_provider_ingress_duplex_audio(
    hap_agent_provider_t *provider, hap_agent_session_id_t session_id,
    hap_agent_response_id_t response_id, const hap_audio_frame_t *frame);
hap_status_t hap_agent_provider_ingress_duplex_text(
    hap_agent_provider_t *provider, hap_agent_session_id_t session_id,
    hap_agent_response_id_t response_id, const hap_agent_text_t *text);

#ifdef __cplusplus
}
#endif
#endif
