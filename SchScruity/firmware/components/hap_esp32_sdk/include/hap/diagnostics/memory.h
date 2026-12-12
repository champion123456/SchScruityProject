/* Memory snapshots and allocation-failure records for Product diagnostics. */
#ifndef HAP_DIAGNOSTICS_MEMORY_H
#define HAP_DIAGNOSTICS_MEMORY_H
#include <stdint.h>
#include <hap/error.h>
#ifdef __cplusplus
extern "C" {
#endif

typedef struct hap_memory_diagnostics hap_memory_diagnostics_t;
#define HAP_MEMORY_SNAPSHOT_VERSION UINT32_C(1)
#define HAP_MEMORY_FAILURE_VERSION UINT32_C(1)
#define HAP_MEMORY_CAP_INTERNAL UINT32_C(1)
#define HAP_MEMORY_CAP_DMA UINT32_C(2)
#define HAP_MEMORY_CAP_EXTERNAL UINT32_C(4)
#define HAP_MEMORY_CAP_BYTE_ACCESS UINT32_C(8)
#define HAP_MEMORY_FAILURE_FUNCTION_BYTES 48

/* All sizes are bytes. Minimum is the platform's boot-time low-water mark.
 * Internal, DMA and external regions may overlap; do not add their totals. */
typedef struct {
  uint64_t free_bytes;
  uint64_t minimum_free_bytes;
  uint64_t largest_free_block_bytes;
} hap_memory_region_t;

typedef struct {
  uint32_t size;
  uint32_t version;
  uint64_t timestamp_us; /* Monotonic sample time, not allocation-failure time. */
  hap_memory_region_t internal;
  hap_memory_region_t dma;
  hap_memory_region_t external;
} hap_memory_snapshot_t;
#define HAP_MEMORY_SNAPSHOT_INITIALIZER \
  { sizeof(hap_memory_snapshot_t), HAP_MEMORY_SNAPSHOT_VERSION, 0, \
    {0, 0, 0}, {0, 0, 0}, {0, 0, 0} }

typedef struct {
  uint32_t size;
  uint32_t version;
  uint64_t timestamp_us; /* Monotonic time captured by the failure hook. */
  uint64_t requested_bytes;
  uint64_t sequence; /* Includes discarded records; resets on start. */
  uint64_t dropped_records; /* Cumulative overflow count at read time. */
  uint32_t capabilities; /* HAP_MEMORY_CAP_* subset; zero may be valid. */
  uint32_t native_capabilities; /* Opaque backend diagnostic value. */
  char function_name[HAP_MEMORY_FAILURE_FUNCTION_BYTES]; /* Copied, truncated. */
} hap_memory_failure_t;
#define HAP_MEMORY_FAILURE_INITIALIZER \
  { sizeof(hap_memory_failure_t), HAP_MEMORY_FAILURE_VERSION, \
    0, 0, 0, 0, 0, 0, {0} }

/* Caller serializes all operations on a handle, including lifecycle; task
 * context only. Initialize size/version with the macros above. Queries require
 * started state. On error outputs are unchanged; larger structs retain their
 * size and extension tail. Snapshot region sampling need not be atomic. */
hap_status_t hap_memory_diagnostics_snapshot(
    hap_memory_diagnostics_t *diagnostics, hap_memory_snapshot_t *out_snapshot);
/* Consumes the oldest record. NOT_FOUND means empty, UNSUPPORTED means failure
 * recording was not selected. Reading performs no heap allocation. */
hap_status_t hap_memory_diagnostics_pop_failure(
    hap_memory_diagnostics_t *diagnostics, hap_memory_failure_t *out_failure);
#ifdef __cplusplus
}
#endif
#endif
