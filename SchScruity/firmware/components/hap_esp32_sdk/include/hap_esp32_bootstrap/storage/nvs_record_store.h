/* ESP32 NVS atomic Record Store factory. */
#ifndef HAP_ESP32_BOOTSTRAP_NVS_RECORD_STORE_H
#define HAP_ESP32_BOOTSTRAP_NVS_RECORD_STORE_H
#include <hap/storage/record_store.h>
#ifdef __cplusplus
extern "C" {
#endif
#define HAP_ESP32_NVS_RECORD_STORE_CONFIG_VERSION UINT32_C(1)
typedef struct {
  uint32_t size, version;
  const char *partition_label;
  const char *product_namespace; /* 1..15 bytes */
  const char *record_key;        /* 1..15 bytes, exclusive to this Store */
  uint32_t maximum_value_bytes;  /* 1..65536 */
  uint32_t worker_stack_bytes;
} hap_esp32_nvs_record_store_config_t;
#define HAP_ESP32_NVS_RECORD_STORE_CONFIG_INITIALIZER(part_, ns_, key_, capacity_) \
  {sizeof(hap_esp32_nvs_record_store_config_t), HAP_ESP32_NVS_RECORD_STORE_CONFIG_VERSION, \
   (part_), (ns_), (key_), (capacity_), 0}
/* First require size to cover size/version; unknown versions then return
 * UNSUPPORTED without reading config fields. Known versions require size >=
 * the complete known prefix before validating fields. Strings are copied.
 * Initializes NVS idempotently,
 * never erases or deinitializes it, and owns only the configured key. Other
 * namespaces/keys may share the partition; multiple Store owners of this key
 * are forbidden. The key claim lasts from create through successful destroy,
 * including stop/retry. Settings owns its whole namespace: sharing that
 * namespace is rejected with ALREADY_EXISTS, even for a different key.
 * HAP NVS Store also owns its whole namespace; an OWNED NVS/Settings partition
 * cannot be shared at all. These factories check each other's claims;
 * Composition must exclude conflicting raw NVS users.
 * Provide enough free NVS pages for both old/new blobs and
 * metadata; maximum_value_bytes is not a reservation or free-space promise.
 * Atomicity uses NVS blob replacement/commit, not several independent keys.
 * A write with ambiguous durable outcome returns COMMIT_UNKNOWN and quarantines
 * the partition for all HAP NVS consumers until reboot. All data operations,
 * including already-open Settings, Wi-Fi and Credential stores, check quarantine
 * under the partition I/O barrier and return COMMIT_UNKNOWN without NVS access.
 * stop still releases live
 * handles; reopening or recreating the Store does not clear this fault. NVS
 * startup recovery on reboot chooses the durable record, which Product must
 * reconcile by its persisted request identity. No implicit partition erase,
 * deinit/reinit, or claim that the pre-write RAM cache remains authoritative. */
hap_status_t hap_esp32_bootstrap_nvs_record_store_create(
    const hap_esp32_nvs_record_store_config_t *config, hap_record_store_t **out_store);
#ifdef __cplusplus
}
#endif
#endif
