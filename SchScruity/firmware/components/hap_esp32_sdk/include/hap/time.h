/*
 * Clock —— 工具层：可注入的单调时钟抽象
 *
 * 提供微秒级单调时间戳，用于事件时间戳和超时计算。
 */
#ifndef HAP_TIME_H
#define HAP_TIME_H

#include <stdint.h>

#include <hap/error.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_CLOCK_CONFIG_VERSION UINT32_C(1)

typedef struct hap_clock hap_clock_t;

/* The context is borrowed and must outlive the clock. */
typedef hap_status_t (*hap_clock_now_fn)(void *context,
                                         uint64_t *out_monotonic_us);

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_clock_now_fn now;
  void *context;
} hap_clock_config_t;

hap_status_t hap_clock_create(const hap_clock_config_t *config,
                              hap_clock_t **out_clock);
/* Returns an injected monotonic timestamp in microseconds, not wall time. */
hap_status_t hap_clock_now_us(const hap_clock_t *clock,
                              uint64_t *out_monotonic_us);
hap_status_t hap_clock_destroy(hap_clock_t *clock);

#ifdef __cplusplus
}
#endif

#endif
