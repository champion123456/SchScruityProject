/* Composition lifecycle for a single versioned Record Store. */
#ifndef HAP_BOOTSTRAP_STORAGE_RECORD_STORE_H
#define HAP_BOOTSTRAP_STORAGE_RECORD_STORE_H
#include <hap/storage/record_store.h>
#include <hap_extension/storage/record_provider.h>
#ifdef __cplusplus
extern "C" {
#endif
#define HAP_RECORD_STORE_CONFIG_VERSION UINT32_C(1)
typedef struct {
  uint32_t size, version;
  const hap_record_provider_ops_t *provider_ops;
  void *provider_context;
  uint32_t maximum_value_bytes; /* 1..65536, excluding the Framework envelope. */
  uint32_t worker_stack_bytes;  /* 0 selects the platform default. */
} hap_record_store_config_t;
#define HAP_RECORD_STORE_CONFIG_INITIALIZER(ops_, context_, capacity_) \
  {sizeof(hap_record_store_config_t), HAP_RECORD_STORE_CONFIG_VERSION, \
   (ops_), (context_), (capacity_), 0}
/* create is passive and copies known config/ops prefixes; same-version sizes
 * may include trailing fields. Config/ops size must first cover size/version;
 * unknown versions then return UNSUPPORTED without reading version-specific
 * fields. A supported version requires its complete known prefix and fields.
 * Provider context ownership
 * transfers only on success. start reads and validates the whole record
 * (bad envelope/checksum -> IO, unsupported envelope -> UNSUPPORTED), then
 * starts the worker. A COMMIT_UNKNOWN write blocks Product reads and writes;
 * successful stop/start reloads authoritative state and clears this latch.
 * Providers can require external recovery and refuse start until then.
 * No corruption recovery may silently erase data.
 * Failed start retains the Store for stop retry; do not call start again
 * before successful stop. Product I/O is allowed only after successful start.
 * stop rejects new writes, waits for the accepted write, then releases worker
 * and Provider runtime resources. timeout_ms budgets lock/join waits; native
 * release operations must be nonblocking. On timeout/failure retain the
 * entire object and retry stop. Never force-delete a worker doing I/O.
 * Successful stop permits start; destroy accepts CREATED or STOPPED. Once
 * destroy is attempted only destroy retries are permitted. Lifecycle calls
 * are owner-serialized, outside the worker and after Product ingress closes. */
hap_status_t hap_bootstrap_record_store_create(const hap_record_store_config_t *config,
    hap_record_store_t **out_store);
hap_status_t hap_bootstrap_record_store_start(hap_record_store_t *store);
hap_status_t hap_bootstrap_record_store_stop(hap_record_store_t *store, uint32_t timeout_ms);
hap_status_t hap_bootstrap_record_store_destroy(hap_record_store_t *store);
#ifdef __cplusplus
}
#endif
#endif
