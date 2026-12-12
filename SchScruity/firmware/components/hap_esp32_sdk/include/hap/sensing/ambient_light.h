/* Ambient Light —— Product API 层：平台无关的环境照度读取能力。 */
#ifndef HAP_SENSING_AMBIENT_LIGHT_H
#define HAP_SENSING_AMBIENT_LIGHT_H

#include <stdint.h>

#include <hap/error.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_AMBIENT_LIGHT_SAMPLE_VERSION UINT32_C(1)
#define HAP_AMBIENT_LIGHT_TIMESTAMP_UNKNOWN_US UINT64_MAX

typedef struct hap_ambient_light hap_ambient_light_t;

typedef struct {
  uint32_t size;
  uint32_t version;
  /* 物理照度，1000 millilux 等于 1 lux。 */
  uint32_t illuminance_millilux;
  /* 本地单调时钟微秒；UINT64_MAX 表示尚无有效样本。 */
  uint64_t measured_at_us;
} hap_ambient_light_sample_t;

#define HAP_AMBIENT_LIGHT_SAMPLE_INITIALIZER                                 \
  {(uint32_t)sizeof(hap_ambient_light_sample_t),                              \
   HAP_AMBIENT_LIGHT_SAMPLE_VERSION, UINT32_C(0),                             \
   HAP_AMBIENT_LIGHT_TIMESTAMP_UNKNOWN_US}

/*
 * 仅在 ACTIVE 状态从普通任务调用；timeout_ms 必须为 1～UINT32_MAX-1。
 * HAP_OK 表示取得一份此前未由该 Facade 返回的完整样本。失败时，结构合法的
 * out_sample 会保留当前 size/version，并清为 0 millilux 和未知时间戳。
 */
hap_status_t hap_ambient_light_read(
    hap_ambient_light_t *ambient_light,
    hap_ambient_light_sample_t *out_sample,
    uint32_t timeout_ms);

#ifdef __cplusplus
}
#endif

#endif
