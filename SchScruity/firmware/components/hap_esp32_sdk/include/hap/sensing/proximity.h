/* Proximity —— Product API 层：平台无关的反射式接近状态读取能力。 */
#ifndef HAP_SENSING_PROXIMITY_H
#define HAP_SENSING_PROXIMITY_H

#include <stdint.h>

#include <hap/error.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_PROXIMITY_SAMPLE_VERSION UINT32_C(1)
#define HAP_PROXIMITY_TIMESTAMP_UNKNOWN_US UINT64_MAX

typedef struct hap_proximity hap_proximity_t;
typedef uint32_t hap_proximity_state_t;

/* UNKNOWN 只用于尚无样本或失败输出；Provider 成功时只能返回 CLEAR 或 NEAR。 */
#define HAP_PROXIMITY_STATE_UNKNOWN UINT32_C(0)
#define HAP_PROXIMITY_STATE_CLEAR UINT32_C(1)
#define HAP_PROXIMITY_STATE_NEAR UINT32_C(2)

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_proximity_state_t state;
  /* 本地单调时钟微秒；UINT64_MAX 表示尚无有效样本。 */
  uint64_t measured_at_us;
} hap_proximity_sample_t;

#define HAP_PROXIMITY_SAMPLE_INITIALIZER                                     \
  {(uint32_t)sizeof(hap_proximity_sample_t), HAP_PROXIMITY_SAMPLE_VERSION,    \
   HAP_PROXIMITY_STATE_UNKNOWN, HAP_PROXIMITY_TIMESTAMP_UNKNOWN_US}

/*
 * 仅在 ACTIVE 状态从普通任务调用；timeout_ms 必须为 1～UINT32_MAX-1。
 * HAP_OK 表示取得一份此前未由该 Facade 返回的完整 CLEAR/NEAR 样本。失败时，
 * 结构合法的 out_sample 会保留当前 size/version，并清为 UNKNOWN 和未知时间戳。
 * 此能力不表示毫米距离，也不暴露传感器原始反射计数。
 */
hap_status_t hap_proximity_read(hap_proximity_t *proximity,
                                hap_proximity_sample_t *out_sample,
                                uint32_t timeout_ms);

#ifdef __cplusplus
}
#endif

#endif
