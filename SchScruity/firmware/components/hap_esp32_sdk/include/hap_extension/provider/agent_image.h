/* Optional Agent Image Port SPI. */
#ifndef HAP_EXTENSION_PROVIDER_AGENT_IMAGE_H
#define HAP_EXTENSION_PROVIDER_AGENT_IMAGE_H
#include <hap/provider_image.h>
#ifdef __cplusplus
extern "C" {
#endif
#define HAP_AGENT_IMAGE_OPS_VERSION UINT32_C(1)
#define HAP_AGENT_IMAGE_CONFIG_VERSION UINT32_C(1)
typedef struct {
  uint32_t size;
  uint32_t version;
  /* Same lifecycle/ownership as Backend begin_session. Copy all accepted input
   * before returning; failure must leave no live request for this generation. */
  hap_status_t (*begin_image)(void *context, hap_agent_session_id_t session_id,
                            const hap_agent_image_request_t *request,
                            uint32_t timeout_ms);
} hap_agent_image_ops_t;
typedef struct {
  uint32_t size;
  uint32_t version;
  const hap_agent_image_ops_t *operations;
  void *context;
} hap_agent_image_config_t;
/* Attach once while CREATED. Requires session-capable Backend. Operations
 * copied, context borrowed until Provider destroy. Uses existing callbacks. */
hap_status_t hap_agent_provider_attach_image(
    hap_agent_provider_t *provider, const hap_agent_image_config_t *config);
#ifdef __cplusplus
}
#endif
#endif
