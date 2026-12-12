/*
 * ESP32 Resource Probe —— 平台 Bootstrap 层：运行时资源门禁探针
 *
 * 在关键生命周期节点（Boot、PTT、上行峰值、TTS 等）采样
 * Task 栈高水位和 Internal Heap / PSRAM 用量，用于验证运行时
 * 资源是否充足。支持合成证据和硬件证据两种模式。
 */
#ifndef HAP_ESP32_BOOTSTRAP_DIAGNOSTICS_RESOURCE_PROBE_H
#define HAP_ESP32_BOOTSTRAP_DIAGNOSTICS_RESOURCE_PROBE_H

#include <stdint.h>

#include <hap/error.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_GATE_RESOURCE_PROBE_CONFIG_VERSION UINT32_C(1)
#define HAP_GATE_RESOURCE_BACKEND_VERSION UINT32_C(1)
#define HAP_GATE_RESOURCE_MAX_TASKS UINT32_C(16)

typedef struct hap_gate_resource_probe hap_gate_resource_probe_t;

typedef uint32_t hap_gate_resource_evidence_origin_t;
#define HAP_GATE_RESOURCE_EVIDENCE_SYNTHETIC UINT32_C(1)
#define HAP_GATE_RESOURCE_EVIDENCE_HARDWARE UINT32_C(2)

typedef uint32_t hap_gate_resource_sample_point_t;
#define HAP_GATE_RESOURCE_SAMPLE_BOOT_READY UINT32_C(0)
#define HAP_GATE_RESOURCE_SAMPLE_BEFORE_PTT UINT32_C(1)
#define HAP_GATE_RESOURCE_SAMPLE_PEAK_UPLINK UINT32_C(2)
#define HAP_GATE_RESOURCE_SAMPLE_PEAK_TTS UINT32_C(3)
#define HAP_GATE_RESOURCE_SAMPLE_AFTER_DISCONNECT UINT32_C(4)
#define HAP_GATE_RESOURCE_SAMPLE_AFTER_TWENTY_SESSIONS UINT32_C(5)
#define HAP_GATE_RESOURCE_SAMPLE_COUNT UINT32_C(6)

typedef struct {
  const char *name;
  void *native_handle;
} hap_gate_resource_task_t;

typedef struct {
  uint32_t internal_total_bytes;
  uint32_t internal_free_bytes;
  uint32_t internal_minimum_free_bytes;
  uint32_t psram_total_bytes;
  uint32_t psram_free_bytes;
  uint32_t psram_minimum_free_bytes;
} hap_gate_resource_heap_sample_t;

typedef hap_status_t (*hap_gate_resource_task_sample_fn)(
    void *user_data, void *native_handle, uint32_t *out_high_water_bytes);
typedef hap_status_t (*hap_gate_resource_heap_sample_fn)(
    void *user_data, hap_gate_resource_heap_sample_t *out_sample);

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_gate_resource_evidence_origin_t evidence_origin;
  hap_gate_resource_task_sample_fn sample_task;
  hap_gate_resource_heap_sample_fn sample_heap;
  void *user_data;
} hap_gate_resource_backend_t;

typedef struct {
  uint32_t task_stack_blocking_below_bytes;
  uint32_t internal_heap_blocking_min_free_bytes;
  uint32_t psram_blocking_used_percent;
} hap_gate_resource_thresholds_t;

typedef struct {
  uint32_t size;
  uint32_t version;
  const char *board_id;
  const hap_gate_resource_task_t *tasks;
  uint32_t task_count;
  hap_gate_resource_thresholds_t thresholds;
  const hap_gate_resource_backend_t *backend;
} hap_gate_resource_probe_config_t;

hap_status_t hap_gate_resource_probe_create(
    const hap_gate_resource_probe_config_t *config,
    hap_gate_resource_probe_t **out_probe);
hap_status_t hap_gate_resource_probe_sample(
    hap_gate_resource_probe_t *probe,
    hap_gate_resource_sample_point_t sample_point);
/*
 * Synthetic evidence always renders decision=blocked. A hardware pass requires
 * all six sampling points and every configured Task/heap metric. The v2 JSON
 * includes the pointwise task and heap samples in addition to aggregate
 * threshold metrics, so a sample-mask bit cannot stand in for the values.
 */
hap_status_t hap_gate_resource_probe_render_json(
    const hap_gate_resource_probe_t *probe, char *out_json,
    uint32_t out_capacity, uint32_t *out_size);
hap_status_t hap_gate_resource_probe_destroy(hap_gate_resource_probe_t *probe);

/* ESP-IDF backend used by product diagnostics; native_handle is TaskHandle_t. */
const hap_gate_resource_backend_t *hap_esp32_gate_resource_backend(void);

#ifdef __cplusplus
}
#endif

#endif

