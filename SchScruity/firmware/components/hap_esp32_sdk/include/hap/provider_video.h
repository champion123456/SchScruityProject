/* Agent Video -- optional sampled-image video channel. */
#ifndef HAP_PROVIDER_VIDEO_H
#define HAP_PROVIDER_VIDEO_H
#include <hap/provider_image.h>
#ifdef __cplusplus
extern "C" {
#endif
#define HAP_AGENT_VIDEO_CONNECT UINT32_C(1)
#define HAP_AGENT_VIDEO_EXIT UINT32_C(2)
#define HAP_AGENT_VIDEO_FRAME_VERSION UINT32_C(1)
typedef struct {
  uint32_t size;
  uint32_t version;
  uint32_t format;
  const uint8_t *data;
  uint32_t data_size_bytes;
} hap_agent_video_frame_t;
#define HAP_AGENT_VIDEO_FRAME_INITIALIZER \
  {(uint32_t)sizeof(hap_agent_video_frame_t), HAP_AGENT_VIDEO_FRAME_VERSION, \
   HAP_AGENT_IMAGE_JPEG, NULL, UINT32_C(0)}
/* Running, idle Provider only. CONNECT/EXIT each creates a reply Session;
 * consume existing Text/Audio/Event and complete_playback after audio drains.
 * No send_audio/end_input for that control Session. HAP_OK means submitted,
 * not server acknowledgement. Do not submit frames until CONNECT's reply is
 * complete. A disconnect invalidates the channel; explicitly CONNECT again.
 * EXIT requires the current reply to finish or be interrupted first. Stop
 * producing frames before EXIT. Provider stop closes the underlying channel.
 * Serialize video operations and stop/destroy externally. timeout_ms bounds
 * submission only; use interrupt for a control reply deadline. */
hap_status_t hap_agent_provider_video_control(
    hap_agent_provider_t *provider, uint32_t action,
    hap_agent_session_id_t *out_session_id, uint32_t timeout_ms);
/* Update the connected channel's latest image without requesting a reply.
 * Frame uses raw JPEG or an exact UTF-8 HTTPS URL span, no NUL. Borrowed only
 * during call, copied on acceptance. Caller owns capture pacing and must not
 * queue old frames: on WOULD_BLOCK drop/retry a fresh frame. Platform bounds
 * apply; oversize returns BUFFER_TOO_SMALL, never truncates. May coexist with
 * a voice Session. No automatic camera capture, upload service or video codec.
 * HAP_OK is local acceptance only. No server frame acknowledgement is exposed. */
hap_status_t hap_agent_provider_send_video_frame(
    hap_agent_provider_t *provider, const hap_agent_video_frame_t *frame,
    uint32_t timeout_ms);
#ifdef __cplusplus
}
#endif
#endif
