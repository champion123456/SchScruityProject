/* Settings Bootstrap -- Composition creation, lifecycle, and factory reset. */
#ifndef HAP_BOOTSTRAP_SETTINGS_STORE_H
#define HAP_BOOTSTRAP_SETTINGS_STORE_H

#include <stdint.h>

#include <hap/error.h>
#include <hap/settings.h>
#include <hap_extension/settings/provider.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_SETTINGS_STORE_CREATE_CONFIG_VERSION UINT32_C(1)

typedef struct {
  uint32_t size;
  uint32_t version;
  const char *product_namespace;
  const hap_settings_provider_ops_t *provider_ops;
  void *provider_context;
} hap_settings_store_create_config_t;

#define HAP_SETTINGS_STORE_CREATE_CONFIG_INITIALIZER(                       \
    namespace_, provider_ops_, provider_context_)                           \
  {(uint32_t)sizeof(hap_settings_store_create_config_t),                    \
   HAP_SETTINGS_STORE_CREATE_CONFIG_VERSION, (namespace_), (provider_ops_), \
   (provider_context_)}

/*
 * Config, namespace text, Provider Ops, and Limits are copied before return.
 * On success the Store owns provider_context; on failure it remains with the
 * caller. Composition owns the returned Store, while Product only borrows it.
 */
hap_status_t hap_bootstrap_settings_store_create(
    const hap_settings_store_create_config_t *config,
    hap_settings_store_t **out_store);

/*
 * Lifecycle is owner-task serialized: create -> start -> quiesce -> stop.
 * A successful stop permits start again. Failed transitions retain the prior
 * Framework state; stop failure must be retried before destroy. A Provider
 * may already have closed resources during failed stop, so only retry stop.
 * quiesce waits for active synchronous operations and rejects further I/O.
 */
hap_status_t hap_bootstrap_settings_store_start(hap_settings_store_t *store);
hap_status_t hap_bootstrap_settings_store_quiesce(
    hap_settings_store_t *store);
hap_status_t hap_bootstrap_settings_store_stop(hap_settings_store_t *store);

/*
 * Clears the complete Product namespace and commits it. This privileged
 * Factory Reset operation is accepted only in QUIESCED state, after Product
 * ingress and workers have been stopped by Composition. Ordinary Forget and
 * default restoration use hap_settings_remove() instead.
 */
hap_status_t hap_bootstrap_settings_store_factory_reset(
    hap_settings_store_t *store);

/* Destroy accepts CREATED or STOPPED and releases the owned Provider. */
hap_status_t hap_bootstrap_settings_store_destroy(
    hap_settings_store_t *store);

#ifdef __cplusplus
}
#endif

#endif
