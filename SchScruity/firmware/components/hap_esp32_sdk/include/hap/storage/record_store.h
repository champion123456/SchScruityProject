/* Atomic, versioned non-secret Product records. Credentials, passwords and
 * tokens belong to Credential Store, never to this byte store. */
#ifndef HAP_STORAGE_RECORD_STORE_H
#define HAP_STORAGE_RECORD_STORE_H
#include <stdint.h>
#include <hap/error.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct hap_record_store hap_record_store_t;
typedef struct {
  uint32_t schema_version;
  uint32_t value_size;
  uint64_t revision;
} hap_record_info_t;
typedef struct {
  uint64_t operation_id;
  uint64_t revision;
  hap_status_t status;
} hap_record_completion_t;
/* One Store owns one record. Task-safe, not ISR-safe. All Product operations
 * use a non-waiting lock; contention returns WOULD_BLOCK. read copies the
 * last durable value from RAM, never waits for Flash. During commit it still
 * returns the previous durable revision. info is required. A NULL/0 buffer
 * queries size (BUFFER_TOO_SMALL). NOT_FOUND includes the retained deletion
 * revision, or zero for a never-created record. Other errors leave outputs
 * untouched. COMMIT_UNKNOWN means authoritative state must be recovered;
 * no cached value or revision is returned. maximum_value_bytes is the
 * configured per-record capacity. */
hap_status_t hap_record_store_read(hap_record_store_t *store, uint8_t *value,
    uint32_t capacity, hap_record_info_t *info);
hap_status_t hap_record_store_get_capacity(hap_record_store_t *store,
    uint32_t *maximum_value_bytes);
/* HAP_OK means accepted, not durable. The bounded input is copied before
 * return. Only one operation or unconsumed completion may be owned at once;
 * otherwise WOULD_BLOCK, without taking input ownership. expected_revision
 * must equal the last durable revision; mismatch returns ALREADY_EXISTS.
 * Nonzero schema and nonempty bytes are required. Successful replacement
 * increments the record revision. Admission errors preserve the record.
 * CAPACITY also covers backend exhaustion; no automatic erase or eviction.
 * Backend outcomes arrive only through take_completion, in the caller's
 * Product context. operation_id is nonzero and unique for this Store object. */
hap_status_t hap_record_store_commit(hap_record_store_t *store,
    uint64_t expected_revision, uint32_t schema_version,
    const uint8_t *value, uint32_t size, uint64_t *operation_id);
/* Deletion commits a versioned tombstone; it does not reset revision to zero. */
hap_status_t hap_record_store_delete(hap_record_store_t *store,
    uint64_t expected_revision, uint64_t *operation_id);
/* Removes one completion by value. WOULD_BLOCK means none is available.
 * HAP_OK in completion.status means an atomic durable commit, including its
 * checksum and version envelope. COMMIT_UNKNOWN blocks all reads/writes;
 * completion.revision is only the last confirmed revision, not a claim that
 * it remains authoritative. Do not retry the mutation until Bootstrap
 * stop/start successfully reloads storage; reconcile using persisted business
 * request identity. Ordinary failure retains the authoritative old record.
 * Polling remains valid after stop, before
 * destroy. A successful start clears the previous completion. */
hap_status_t hap_record_store_take_completion(hap_record_store_t *store,
    hap_record_completion_t *completion);
#ifdef __cplusplus
}
#endif
#endif
