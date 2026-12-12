/* Composition lifecycle for a memory diagnostics backend. */
#ifndef HAP_BOOTSTRAP_DIAGNOSTICS_MEMORY_H
#define HAP_BOOTSTRAP_DIAGNOSTICS_MEMORY_H
#include <hap/diagnostics/memory.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Serialized by the owner with queries. Start is passive -> started; failed
 * start leaves passive. Repeated start returns INVALID_STATE. */
hap_status_t hap_bootstrap_memory_diagnostics_start(hap_memory_diagnostics_t *diagnostics);
/* Idempotent. Success fences backend callbacks; failure retains started state
 * and ownership so stop can be retried. */
hap_status_t hap_bootstrap_memory_diagnostics_stop(hap_memory_diagnostics_t *diagnostics);
/* Only passive/stopped objects can be destroyed. Success frees the handle and
 * the owned backend context. No concurrent readers may remain. */
hap_status_t hap_bootstrap_memory_diagnostics_destroy(hap_memory_diagnostics_t *diagnostics);
#ifdef __cplusplus
}
#endif
#endif
