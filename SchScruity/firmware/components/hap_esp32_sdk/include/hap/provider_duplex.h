/* Continuous Agent audio sessions and response-scoped Product callbacks. */
#ifndef HAP_PROVIDER_DUPLEX_H
#define HAP_PROVIDER_DUPLEX_H

#include <hap/provider.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_AGENT_DUPLEX_EVENT_VERSION UINT32_C(1)
#define HAP_AGENT_DUPLEX_CALLBACKS_VERSION UINT32_C(1)

typedef uint32_t hap_agent_response_id_t;
#define HAP_AGENT_RESPONSE_ID_INVALID UINT32_C(0)

typedef uint32_t hap_agent_duplex_event_type_t;
#define HAP_AGENT_DUPLEX_INPUT_STARTED UINT32_C(1)
#define HAP_AGENT_DUPLEX_INPUT_ENDED UINT32_C(2)
#define HAP_AGENT_DUPLEX_RESPONSE_STARTED UINT32_C(3)
#define HAP_AGENT_DUPLEX_RESPONSE_EOS UINT32_C(4)
#define HAP_AGENT_DUPLEX_RESPONSE_COMPLETED UINT32_C(5)

/*
 * session_id identifies a continuous conversation, from begin_session(DUPLEX)
 * to interrupt/stop or a terminal Provider event. Response IDs are nonzero,
 * strictly increasing within that session, and never reused. INPUT_STARTED
 * and INPUT_ENDED carry response_id == 0. INPUT_STARTED fences the old response
 * before its callback is queued; it does not close upstream audio. INPUT_ENDED
 * reports a remote speech endpoint and likewise keeps upstream open.
 *
 * RESPONSE_STARTED precedes all text/PCM for one reply, including text-only
 * replies. EOS follows its last text/PCM and does not end the conversation.
 * COMPLETED follows a successful complete_response call. Input events survive
 * response replacement; queued callbacks for retired responses are discarded.
 * An already executing old response callback may finish before INPUT_STARTED
 * is delivered. All callbacks share the Provider's single FIFO executor.
 * Connection/session errors still use hap_agent_callbacks_t.on_event.
 */
typedef struct {
  uint32_t size;
  uint32_t version;
  hap_agent_duplex_event_type_t type;
  hap_agent_session_id_t session_id;
  hap_agent_response_id_t response_id;
} hap_agent_duplex_event_t;

typedef void (*hap_agent_duplex_event_callback_fn)(
    void *user_data, const hap_agent_duplex_event_t *event);
typedef void (*hap_agent_duplex_audio_callback_fn)(
    void *user_data, hap_agent_session_id_t session_id,
    hap_agent_response_id_t response_id, const hap_audio_frame_t *frame);
typedef void (*hap_agent_duplex_text_callback_fn)(
    void *user_data, hap_agent_session_id_t session_id,
    hap_agent_response_id_t response_id, const hap_agent_text_t *text);

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_agent_duplex_event_callback_fn on_event;
  hap_agent_duplex_audio_callback_fn on_audio;
  hap_agent_duplex_text_callback_fn on_text;
  void *user_data;
} hap_agent_duplex_callbacks_t;

/*
 * Copies callbacks while the Provider is CREATED/STOPPED. on_event and
 * on_audio are required; on_text may be NULL to discard reply text. user_data
 * is borrowed until Provider stop returns. Payloads are borrowed until each
 * callback returns. Callbacks must be short and must not invoke Provider
 * lifecycle methods. A running duplex session uses these callbacks for its
 * response data, and the ordinary Provider callback for terminal errors.
 * Returns UNSUPPORTED when the Backend has no Duplex Port.
 */
hap_status_t hap_agent_provider_set_duplex_callbacks(
    hap_agent_provider_t *provider,
    const hap_agent_duplex_callbacks_t *callbacks);

/*
 * Owner-only, serialized with other commands. Call after matching EOS AND
 * local Sink output completion. Bounded timeout; UINT32_MAX is invalid. WOULD_BLOCK
 * means completion is pending: retry the SAME response ID while continuing
 * upstream pumping. CANCELLED means that reply was superseded; never retry it
 * against a newer reply. Success queues COMPLETED without ending the session.
 * The Backend must check response identity when actually submitting the wire
 * acknowledgement, not merely when this function first accepts the request.
 */
hap_status_t hap_agent_provider_complete_response(
    hap_agent_provider_t *provider, hap_agent_session_id_t session_id,
    hap_agent_response_id_t response_id, uint32_t timeout_ms);

#ifdef __cplusplus
}
#endif
#endif
