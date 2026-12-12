/* ESP32 NVS storage -- named Blob access for Composition and platform adapters. */
#ifndef HAP_ESP32_BOOTSTRAP_STORAGE_NVS_H
#define HAP_ESP32_BOOTSTRAP_STORAGE_NVS_H
#include <stdint.h>
#include <hap/error.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct hap_esp32_nvs_store hap_esp32_nvs_store_t;
#define HAP_ESP32_NVS_STORE_CONFIG_VERSION UINT32_C(1)
#define HAP_ESP32_NVS_PARTITION_SHARED UINT32_C(1)
#define HAP_ESP32_NVS_PARTITION_OWNED UINT32_C(2)

typedef struct {
  uint32_t size;
  uint32_t version;
  const char *partition_label; /* Existing data/nvs partition, non-empty. */
  const char *namespace_name; /* Non-empty, at most 15 bytes excluding NUL. */
  uint32_t partition_ownership; /* One of the SHARED/OWNED constants above. */
} hap_esp32_nvs_store_config_t;
#define HAP_ESP32_NVS_STORE_CONFIG_INITIALIZER(partition_, namespace_) \
  {(uint32_t)sizeof(hap_esp32_nvs_store_config_t), \
   HAP_ESP32_NVS_STORE_CONFIG_VERSION, (partition_), (namespace_), \
   HAP_ESP32_NVS_PARTITION_SHARED}

/*
 * Initializes the partition and opens one namespace for Blob access. Config
 * and strings are copied before return; failure clears *out_store. SHARED
 * never erases or deinitializes the partition. OWNED requires exclusive
 * partition ownership and deinitializes it at destroy. No implicit erase,
 * format conversion, credential provisioning, or encryption is performed.
 * The owner must serialize create/destroy and stop all borrowers before
 * destroy/clear. A namespace has one logical owner; do not open it behind
 * an active Wi-Fi/Credential/Settings owner for independent management.
 * Creation claims the namespace (or the whole OWNED partition) until
 * successful destroy. Conflicts with other HAP NVS/Settings/Record owners
 * return ALREADY_EXISTS. Composition must exclude conflicting raw NVS users.
 * A partition quarantined by Settings or a Record Store returns COMMIT_UNKNOWN;
 * reopening a handle does not clear quarantine. NVS recovery requires reboot.
 * INVALID_ARGUMENT: malformed config; UNSUPPORTED: version mismatch;
 * NO_MEMORY/CAPACITY/IO: allocation, NVS space, or backend failure.
 */
hap_status_t hap_esp32_bootstrap_nvs_store_create(
    const hap_esp32_nvs_store_config_t *config, hap_esp32_nvs_store_t **out_store);

/*
 * All I/O is synchronous and task-safe on the same handle, never ISR-safe.
 * Keys contain 1..15 bytes with no NUL; key_size excludes the terminator.
 * Values are non-empty Blobs, preserving names and bytes without an envelope.
 * Buffers are borrowed until return. HAP_OK includes nvs_commit completion.
 * No separate commit is needed. CAPACITY covers backend size/space limits;
 * INVALID_STATE covers a closed handle; other backend errors return IO.
 * After a backend error, callers must re-read/reconcile; failure is not a
 * transaction rollback guarantee. Total capacity depends on the partition.
 * Every operation checks partition quarantine under the shared I/O lock.
 * COMMIT_UNKNOWN from quarantine performs no NVS access, including on handles
 * opened before the fault. Destroy remains available to release resources.
 */
hap_status_t hap_esp32_nvs_store_write(hap_esp32_nvs_store_t *store,
    const char *key, uint32_t key_size, const uint8_t *value, uint32_t value_size);

/*
 * NULL buffer + zero capacity queries length. BUFFER_TOO_SMALL reports the
 * required size, NOT_FOUND reports zero; neither changes the output buffer.
 * Other errors provide no usable bytes. out_value_size is required.
 */
hap_status_t hap_esp32_nvs_store_read(hap_esp32_nvs_store_t *store,
    const char *key, uint32_t key_size, uint8_t *out_value,
    uint32_t out_value_capacity, uint32_t *out_value_size);

/* Same key/thread rules as write. Missing keys return NOT_FOUND. */
hap_status_t hap_esp32_nvs_store_remove(hap_esp32_nvs_store_t *store,
    const char *key, uint32_t key_size);
/* Privileged owner operation: erases only this namespace, then commits. */
hap_status_t hap_esp32_nvs_store_clear(hap_esp32_nvs_store_t *store);

typedef struct {
  const char *key;
  uint32_t key_size;
  const uint8_t *value;
  uint32_t value_size;
} hap_esp32_nvs_blob_t;
/*
 * Writes a non-empty batch on a temporary handle and performs one commit.
 * Entries obey write's bounds and are borrowed until return. The same-store
 * lock spans the whole operation. This is NOT a multi-key transaction:
 * partial updates can survive errors/power loss. Related atomic state must
 * be encoded in one Blob, as Wi-Fi pending/committed credentials are.
 */
hap_status_t hap_esp32_nvs_store_write_batch(hap_esp32_nvs_store_t *store,
    const hap_esp32_nvs_blob_t *entries, uint32_t count);

/*
 * Success closes/releases the handle. Failure retains ownership for retry;
 * OWNED deinit failure may already have closed NVS, so only destroy may be
 * retried. The owner must ensure no other tasks can enter I/O/destroy.
 */
hap_status_t hap_esp32_nvs_store_destroy(hap_esp32_nvs_store_t *store);

#ifdef __cplusplus
}
#endif
#endif
