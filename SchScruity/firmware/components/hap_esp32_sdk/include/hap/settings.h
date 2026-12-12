/* Product Settings -- small, non-secret persistent values for Product code. */
#ifndef HAP_SETTINGS_H
#define HAP_SETTINGS_H

#include <stdint.h>

#include <hap/error.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct hap_settings_store hap_settings_store_t;
/* Product assigns stable, nonzero IDs; the selected Provider may bound them. */
typedef uint32_t hap_setting_id_t;

/*
 * Settings calls are synchronous, task-safe, and not ISR-safe. The Store must
 * be STARTED. out_value_size is always required. A NULL buffer with zero
 * capacity queries the required size and returns BUFFER_TOO_SMALL for an
 * existing value. NOT_FOUND reports size zero. Neither status modifies the
 * output buffer. Other errors do not provide usable value bytes.
 */
hap_status_t hap_settings_read(hap_settings_store_t *store,
                               hap_setting_id_t setting_id,
                               uint8_t *out_value,
                               uint32_t out_value_capacity,
                               uint32_t *out_value_size);

/*
 * Writes one non-empty value. HAP_OK means the Provider completed the atomic
 * single-value commit. CAPACITY covers both the single-value limit and an
 * exhausted backend. Product records must use a versioned byte encoding, not
 * a C structure's in-memory representation.
 * The input is borrowed only until return. No separate commit call is needed;
 * multiple writes are independent commits, not a multi-value transaction.
 * COMMIT_UNKNOWN is preserved from the Provider: storage may contain the old
 * or the new complete value. Read back authoritative storage before relying
 * on cached state or retrying; neither success nor rollback can be inferred.
 * Reads may remain COMMIT_UNKNOWN until the selected Provider's recovery
 * procedure completes; restarting the Store alone may not be sufficient.
 */
hap_status_t hap_settings_write(hap_settings_store_t *store,
                                hap_setting_id_t setting_id,
                                const uint8_t *value,
                                uint32_t value_size);

/*
 * Idempotent: removing an absent Setting ID returns HAP_OK. Otherwise HAP_OK
 * means the removal was committed. Same Store/thread restrictions as read().
 */
hap_status_t hap_settings_remove(hap_settings_store_t *store,
                                 hap_setting_id_t setting_id);

/*
 * Fixed-width scalar helpers use Framework-defined little-endian encoding.
 * bool accepts only 0/1; a stored byte outside that range returns IO. Stored
 * values have no type tag: Product must keep each ID's encoding stable.
 * Read helpers leave their output unchanged on failure. Wrong-sized values
 * return IO if shorter, BUFFER_TOO_SMALL if longer than the expected encoding.
 */
hap_status_t hap_settings_read_bool(hap_settings_store_t *store,
                                    hap_setting_id_t setting_id,
                                    uint8_t *out_value);
hap_status_t hap_settings_write_bool(hap_settings_store_t *store,
                                     hap_setting_id_t setting_id,
                                     uint8_t value);
hap_status_t hap_settings_read_u32(hap_settings_store_t *store,
                                   hap_setting_id_t setting_id,
                                   uint32_t *out_value);
hap_status_t hap_settings_write_u32(hap_settings_store_t *store,
                                    hap_setting_id_t setting_id,
                                    uint32_t value);
hap_status_t hap_settings_read_i32(hap_settings_store_t *store,
                                   hap_setting_id_t setting_id,
                                   int32_t *out_value);
hap_status_t hap_settings_write_i32(hap_settings_store_t *store,
                                    hap_setting_id_t setting_id,
                                    int32_t value);
hap_status_t hap_settings_read_u64(hap_settings_store_t *store,
                                   hap_setting_id_t setting_id,
                                   uint64_t *out_value);
hap_status_t hap_settings_write_u64(hap_settings_store_t *store,
                                    hap_setting_id_t setting_id,
                                    uint64_t value);
hap_status_t hap_settings_read_i64(hap_settings_store_t *store,
                                   hap_setting_id_t setting_id,
                                   int64_t *out_value);
hap_status_t hap_settings_write_i64(hap_settings_store_t *store,
                                    hap_setting_id_t setting_id,
                                    int64_t value);

#ifdef __cplusplus
}
#endif

#endif
