/* Battery —— Product API 层：平台无关的只读电量感知。 */
#ifndef HAP_SENSING_BATTERY_H
#define HAP_SENSING_BATTERY_H

#include <stdint.h>

#include <hap/error.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_BATTERY_SAMPLE_VERSION UINT32_C(1)
#define HAP_BATTERY_TIMESTAMP_UNKNOWN_US UINT64_MAX
#define HAP_BATTERY_VALUE_UNKNOWN UINT32_MAX

typedef struct hap_battery hap_battery_t;

typedef uint32_t hap_battery_presence_t;
#define HAP_BATTERY_PRESENCE_UNKNOWN ((hap_battery_presence_t)0)
#define HAP_BATTERY_ABSENT ((hap_battery_presence_t)1)
#define HAP_BATTERY_PRESENT ((hap_battery_presence_t)2)

typedef uint32_t hap_battery_charge_state_t;
#define HAP_BATTERY_CHARGE_UNKNOWN ((hap_battery_charge_state_t)0)
#define HAP_BATTERY_NOT_CHARGING ((hap_battery_charge_state_t)1)
#define HAP_BATTERY_CHARGING ((hap_battery_charge_state_t)2)
#define HAP_BATTERY_DISCHARGING ((hap_battery_charge_state_t)3)

typedef struct {
  uint32_t size;
  uint32_t version;
  /* UNKNOWN 表示无法判断，ABSENT 必须有硬件检测依据，不能用 I/O 失败推断。 */
  hap_battery_presence_t presence;
  /* NOT_CHARGING 不承诺满电；无法判断充电方向时使用 UNKNOWN。 */
  hap_battery_charge_state_t charge_state;
  /* 0～100；未知/不支持用 VALUE_UNKNOWN。硬件百分比或显式估算值；
   * 估算来源由 Composition/展示约定标明，不能把未知编码成 0。 */
  uint32_t percentage;
  /* 电池端电压，单位微伏；未知/不支持用 VALUE_UNKNOWN。 */
  uint32_t voltage_uv;
  /* 本次观测完成的本地单调时钟微秒，不表示 ADC 转换时刻。 */
  uint64_t measured_at_us;
} hap_battery_sample_t;

#define HAP_BATTERY_SAMPLE_INITIALIZER                                      \
  {(uint32_t)sizeof(hap_battery_sample_t), HAP_BATTERY_SAMPLE_VERSION,          \
   HAP_BATTERY_PRESENCE_UNKNOWN, HAP_BATTERY_CHARGE_UNKNOWN,                   \
   HAP_BATTERY_VALUE_UNKNOWN, HAP_BATTERY_VALUE_UNKNOWN,                       \
   HAP_BATTERY_TIMESTAMP_UNKNOWN_US}

/*
 * ACTIVE 状态从普通任务同步读取，timeout_ms 必须为 1～UINT32_MAX-1。
 * 串行锁等待与 Provider I/O 各自使用该有限超时，不是整个调用的总 deadline。
 * HAP_OK 可携带部分或全部未知字段；ABSENT 时百分比、电压及充电状态均须未知。
 * 失败时合法 out_sample 清为未知并保留 size/version；不返回旧样本。
 * 不得持有生命周期 Owner 的锁重入 read；同一 Handle 的读取由 Framework 串行化。
 */
hap_status_t hap_battery_read(hap_battery_t *battery,
                              hap_battery_sample_t *out_sample,
                              uint32_t timeout_ms);

#ifdef __cplusplus
}
#endif

#endif
