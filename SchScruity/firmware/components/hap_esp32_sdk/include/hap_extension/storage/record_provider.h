/* Replaceable atomic blob backend for Record Store. */
#ifndef HAP_EXTENSION_STORAGE_RECORD_PROVIDER_H
#define HAP_EXTENSION_STORAGE_RECORD_PROVIDER_H
#include <stdint.h>
#include <hap/error.h>
#ifdef __cplusplus
extern "C" {
#endif
#define HAP_RECORD_PROVIDER_OPS_VERSION UINT32_C(1)
/* The Provider owns the configured namespace/key exclusively. Framework
 * serializes calls and supplies a checksummed envelope, up to configured
 * maximum_value_bytes + 32. read returns NOT_FOUND for an absent key, reports
 * required size on BUFFER_TOO_SMALL, and never truncates silently.
 * replace borrows bytes until return: HAP_OK guarantees durable atomic
 * replacement, power loss recovers either complete old or complete new data.
 * Errors other than COMMIT_UNKNOWN guarantee the previous record remains
 * authoritative. COMMIT_UNKNOWN means replacement may have committed; the
 * Store blocks reads/writes until successful stop/start reloads authoritative
 * storage. A Provider unable to recover safely in start must keep returning
 * COMMIT_UNKNOWN until external recovery (e.g. reboot). No implicit
 * formatting, erasing unrelated data or cross-key transactions are allowed.
 * start/read run during owner-serialized startup; replace runs on the Store
 * worker. stop/destroy must be nonblocking resource releases, with no I/O
 * still running; failures retain resources for retry. stop also accepts a
 * partially failed start. Other implementations may use different media.
 * Same-version ops accept size >= sizeof(current ops); only the known prefix
 * is copied. Once size covers size/version, unknown versions return
 * UNSUPPORTED before any function pointer is read or validated. */
typedef struct {
  uint32_t size, version;
  hap_status_t (*start)(void *context);
  hap_status_t (*read)(void *context, uint8_t *value, uint32_t capacity, uint32_t *size);
  hap_status_t (*replace)(void *context, const uint8_t *value, uint32_t size);
  hap_status_t (*stop)(void *context);
  hap_status_t (*destroy)(void *context);
} hap_record_provider_ops_t;
#ifdef __cplusplus
}
#endif
#endif
