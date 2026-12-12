/* Optional Agent Video Port SPI. */
#ifndef HAP_EXTENSION_PROVIDER_AGENT_VIDEO_H
#define HAP_EXTENSION_PROVIDER_AGENT_VIDEO_H
#include <hap/provider_video.h>
#ifdef __cplusplus
extern "C" {
#endif
#define HAP_AGENT_VIDEO_OPS_VERSION UINT32_C(1)
#define HAP_AGENT_VIDEO_CONFIG_VERSION UINT32_C(1)
typedef struct {
  uint32_t size;
  uint32_t version;
  /* Uses the existing Session callbacks and begin_session failure contract. */
  hap_status_t (*control)(void *, hap_agent_session_id_t, uint32_t, uint32_t);
  /* Must copy accepted bytes, bound buffering, serialize transport access and
   * reject frames after disconnect/exit. Backend stop quiesces all work. */
  hap_status_t (*send_frame)(void *, const hap_agent_video_frame_t *, uint32_t);
} hap_agent_video_ops_t;
typedef struct {
  uint32_t size;
  uint32_t version;
  const hap_agent_video_ops_t *operations;
  void *context;
} hap_agent_video_config_t;
/* Attach once while CREATED to a session-capable Backend. Ops copied; context
 * borrowed until destroy. Provider callbacks are reused, not duplicated. */
hap_status_t hap_agent_provider_attach_video(
    hap_agent_provider_t *, const hap_agent_video_config_t *);
#ifdef __cplusplus
}
#endif
#endif
