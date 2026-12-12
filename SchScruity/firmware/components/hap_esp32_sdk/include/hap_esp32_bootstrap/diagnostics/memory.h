/* ESP-IDF heap diagnostics factory and optional allocation-failure hook. */
#ifndef HAP_ESP32_BOOTSTRAP_DIAGNOSTICS_MEMORY_H
#define HAP_ESP32_BOOTSTRAP_DIAGNOSTICS_MEMORY_H
#include <stddef.h>
#include <hap/diagnostics/memory.h>
#ifdef __cplusplus
extern "C" {
#endif
#define HAP_ESP32_MEMORY_CONFIG_VERSION UINT32_C(1)
#define HAP_ESP32_MEMORY_SNAPSHOT_ONLY UINT32_C(0)
#define HAP_ESP32_MEMORY_INSTALL_FAILURE_HOOK UINT32_C(1)
#define HAP_ESP32_MEMORY_FORWARD_FAILURE_HOOK UINT32_C(2)
#define HAP_ESP32_MEMORY_FAILURE_CAPACITY UINT32_C(8)
typedef struct {
  uint32_t size;
  uint32_t version;
  uint32_t failure_mode;
} hap_esp32_memory_config_t;
/* Passive create. Snapshot groups are INTERNAL|8BIT, DMA|INTERNAL|8BIT and
 * SPIRAM|8BIT; absent PSRAM reports zeros. No Board Descriptor is required.
 * Composition serializes lifecycle across these backends. Snapshot-only
 * objects can coexist; only one started recording owner is allowed.
 *
 * INSTALL explicitly replaces IDF's global failed-allocation callback at start.
 * IDF cannot discover/restore a previous callback or unregister with NULL.
 * The owner must ensure exclusive hook use. Stop fences recording, then leaves
 * a permanently safe inert trampoline; it holds no released object pointers.
 * No other component may replace the callback while this owner is started.
 * FORWARD leaves IDF registration untouched: an existing callback forwards to
 * the function below. Stop fences recording in either mode.
 *
 * Recording uses a fixed internal-RAM journal, no allocation or logging. When
 * full it preserves earliest records and counts drops; start clears history.
 * Snapshot data is sampled at query time, never claimed to be failure-time
 * heap state. There are no tasks, timers, logs or thresholds in this backend. */
hap_status_t hap_esp32_bootstrap_memory_diagnostics_create(
    const hap_esp32_memory_config_t *config,
    hap_memory_diagnostics_t **out_diagnostics);
/* Call from an existing IDF failed-allocation hook in FORWARD mode. Arguments
 * are the unchanged IDF callback values; no work occurs without a recording
 * owner. Bounded, allocation-free and task/ISR safe under IDF callback rules.
 * function_name must be readable during the call; it is copied, never retained. */
void hap_esp32_memory_record_allocation_failure(
    size_t requested_bytes, uint32_t native_capabilities,
    const char *function_name);
#ifdef __cplusplus
}
#endif
#endif
