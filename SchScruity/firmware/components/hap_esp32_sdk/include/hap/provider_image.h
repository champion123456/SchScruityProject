/* Agent Image -- single-image question input. */
#ifndef HAP_PROVIDER_IMAGE_H
#define HAP_PROVIDER_IMAGE_H
#include <stddef.h>
#include <hap/provider.h>
#ifdef __cplusplus
extern "C" {
#endif
#define HAP_AGENT_IMAGE_REQUEST_VERSION UINT32_C(1)
#define HAP_AGENT_IMAGE_JPEG UINT32_C(1)
#define HAP_AGENT_IMAGE_HTTPS_URL UINT32_C(2)
typedef struct {
  uint32_t size;
  uint32_t version;
  uint32_t format;
  const uint8_t *data;
  uint32_t data_size_bytes;
  hap_agent_text_t question;
} hap_agent_image_request_t;
#define HAP_AGENT_IMAGE_REQUEST_INITIALIZER \
  {(uint32_t)sizeof(hap_agent_image_request_t), HAP_AGENT_IMAGE_REQUEST_VERSION, \
   HAP_AGENT_IMAGE_JPEG, NULL, UINT32_C(0), \
   {(uint32_t)sizeof(hap_agent_text_t), HAP_AGENT_TEXT_VERSION, NULL, UINT32_C(0)}}
/* Begins one independent question while Provider is running and idle.
 * JPEG is raw bytes, not Base64. URL is an exact UTF-8 HTTPS byte span without
 * NUL; URL fetching is done by the cloud. question is nonempty UTF-8, no NUL.
 * Data is borrowed only during this call; accepted input is copied by Backend.
 * HAP_OK means accepted, not cloud completion. out_session_id identifies the
 * existing Event/Text/Audio callbacks. Do not send_audio/end_input on this
 * session. Use interrupt for cancellation and complete_playback after draining
 * response audio; stop remains the callback barrier. No implicit response
 * timeout: the caller must interrupt if its response deadline expires.
 * Missing Image Port returns UNSUPPORTED. Backend limits may return
 * BUFFER_TOO_SMALL without truncation. Calls can deliver callbacks before
 * returning, just as begin_session does. timeout_ms bounds submission only. */
hap_status_t hap_agent_provider_begin_image(
    hap_agent_provider_t *provider, const hap_agent_image_request_t *request,
    hap_agent_session_id_t *out_session_id, uint32_t timeout_ms);
#ifdef __cplusplus
}
#endif
#endif
