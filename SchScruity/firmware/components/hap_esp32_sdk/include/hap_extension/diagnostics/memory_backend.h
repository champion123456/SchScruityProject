/* Replaceable memory diagnostics backend SPI for extension implementers. */
#ifndef HAP_EXTENSION_DIAGNOSTICS_MEMORY_BACKEND_H
#define HAP_EXTENSION_DIAGNOSTICS_MEMORY_BACKEND_H
#include <hap/diagnostics/memory.h>
#ifdef __cplusplus
extern "C" {
#endif
#define HAP_MEMORY_BACKEND_VERSION UINT32_C(1)
/* Every operation is required. Calls are serialized by the Composition owner.
 * start failure must fully roll back; stop success fences all callbacks into
 * context. destroy runs only while passive and releases context. snapshot and
 * pop_failure must not allocate. Return UNSUPPORTED for unsupported recording,
 * NOT_FOUND for an empty journal. Backend callbacks must not re-enter facade. */
typedef struct {
  uint32_t size;
  uint32_t version;
  hap_status_t (*start)(void *context);
  hap_status_t (*stop)(void *context);
  void (*destroy)(void *context);
  hap_status_t (*snapshot)(void *context, hap_memory_snapshot_t *out_snapshot);
  hap_status_t (*pop_failure)(void *context, hap_memory_failure_t *out_failure);
} hap_memory_backend_ops_t;
typedef struct {
  uint32_t size;
  uint32_t version;
  hap_memory_backend_ops_t ops;
  void *context;
} hap_memory_backend_config_t;
/* Passive create copies ops and takes ownership of non-NULL context only on
 * success. On failure *out_diagnostics is NULL and caller retains context. */
hap_status_t hap_memory_backend_create(
    const hap_memory_backend_config_t *config,
    hap_memory_diagnostics_t **out_diagnostics);
#ifdef __cplusplus
}
#endif
#endif
