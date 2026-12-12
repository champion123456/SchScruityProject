/* Settings Provider SPI -- replaceable persistent backend contract. */
#ifndef HAP_EXTENSION_SETTINGS_PROVIDER_H
#define HAP_EXTENSION_SETTINGS_PROVIDER_H

#include <stdint.h>

#include <hap/error.h>
#include <hap/settings.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_SETTINGS_PROVIDER_LIMITS_VERSION UINT32_C(1)
#define HAP_SETTINGS_PROVIDER_OPS_VERSION UINT32_C(1)

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_setting_id_t minimum_setting_id;
  hap_setting_id_t maximum_setting_id;
  uint32_t maximum_value_size_bytes;
  /* Zero means the backend cannot expose a stable static total. */
  uint32_t total_capacity_bytes;
  /* Must be nonzero: HAP Settings requires atomic single-value replacement. */
  uint32_t atomic_single_value_write;
} hap_settings_provider_limits_t;

#define HAP_SETTINGS_PROVIDER_LIMITS_INITIALIZER(                            \
    minimum_id_, maximum_id_, maximum_value_size_, total_capacity_)         \
  {(uint32_t)sizeof(hap_settings_provider_limits_t),                        \
   HAP_SETTINGS_PROVIDER_LIMITS_VERSION, (minimum_id_), (maximum_id_),      \
   (maximum_value_size_), (total_capacity_), UINT32_C(1)}

/*
 * Framework serializes every call for one Provider context. start() borrows
 * product_namespace only for the call. read() follows hap_settings_read()
 * buffer semantics. write() must commit before returning HAP_OK. If commit
 * acknowledgement is ambiguous, return COMMIT_UNKNOWN, not ordinary IO.
 * Until backend recovery makes an authoritative complete value available,
 * reads must also return COMMIT_UNKNOWN, never an uncommitted cached value.
 * Document any required platform recovery, including reboot, in the Provider's
 * factory contract; restarting a consumer need not recover the backend.
 * The Facade preserves this distinction for callers. remove()
 * returns NOT_FOUND for an absent key; the Facade makes Product remove
 * idempotent. clear() is a privileged whole-namespace operation and is called
 * only after the Store has quiesced. stop() closes runtime resources;
 * destroy() releases provider_context after a successful Store create.
 */
typedef struct {
  uint32_t size;
  uint32_t version;
  hap_status_t (*get_limits)(
      void *provider_context, hap_settings_provider_limits_t *out_limits);
  hap_status_t (*start)(void *provider_context,
                        const char *product_namespace);
  hap_status_t (*quiesce)(void *provider_context);
  hap_status_t (*stop)(void *provider_context);
  hap_status_t (*read)(void *provider_context,
                       hap_setting_id_t setting_id,
                       uint8_t *out_value,
                       uint32_t out_value_capacity,
                       uint32_t *out_value_size);
  hap_status_t (*write)(void *provider_context,
                        hap_setting_id_t setting_id,
                        const uint8_t *value,
                        uint32_t value_size);
  hap_status_t (*remove)(void *provider_context,
                         hap_setting_id_t setting_id);
  hap_status_t (*clear)(void *provider_context);
  hap_status_t (*destroy)(void *provider_context);
} hap_settings_provider_ops_t;

#ifdef __cplusplus
}
#endif

#endif
