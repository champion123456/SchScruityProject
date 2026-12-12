/* Battery Bootstrap —— Composition 层：电量感知能力生命周期。 */
#ifndef HAP_BOOTSTRAP_SENSING_BATTERY_H
#define HAP_BOOTSTRAP_SENSING_BATTERY_H

#include <hap/error.h>
#include <hap/sensing/battery.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Composition Owner 串行执行 start -> activate -> quiesce -> stop -> destroy。
 * create 保持被动；start 失败后仍可安全重试。quiesce 先关闭新 read 入口，再要求
 * Provider 取消阻塞 read，并等待已经开始的公共 read（含等待串行锁者）全部退出。
 * quiesce 失败后读取入口仍保持关闭，只能重试 quiesce，不能 read 或 stop。
 * stop 成功是硬件访问屏障；STOPPED 实例可以再次 start。
 * destroy 的 Provider 回调失败时 Facade、context 和所有权保留，但对象进入关闭
 * 状态，此后只能用同一 Facade 重试 destroy；回调成功即完成不可逆销毁提交，
 * Facade 不再可用。
 */
/*
 * Composition 可选的纯软件电压估算，不访问硬件或分配资源。empty_uv/full_uv
 * 由电池集成方提供，须满足 0 < empty_uv < full_uv < VALUE_UNKNOWN。
 * 对合法样本中未知的 percentage 做线性估算，区间外钳位 0/100；已有百分比不覆盖。
 * ABSENT、未知或零电压、未知观测时间保留未知百分比。参数错误时样本不变。
 * 估算不代表真实 SOC，不推断 presence/charge_state，不改变电压或时间戳。
 * 调用方必须向用户标明“电压估算”；100 只表示达到配置的映射上限，不能表示
 * 已充满或充电结束。负载、充电、温度、老化影响端电压，端电压不等于静置开路电压。
 * 此函数不识别供电切换，不应据相邻估算值计算容量损失或剩余续航。
 */
hap_status_t hap_bootstrap_battery_estimate_percentage(
    hap_battery_sample_t *sample, uint32_t empty_uv, uint32_t full_uv);

typedef struct hap_battery_voltage_estimator hap_battery_voltage_estimator_t;
#define HAP_BATTERY_VOLTAGE_ESTIMATOR_CONFIG_VERSION UINT32_C(1)

typedef struct {
  uint32_t size;
  uint32_t version;
  uint32_t empty_uv;
  uint32_t full_uv;
  /* 连续适用的观测窗口，1～UINT32_MAX-1 ms；不是电化学静置时长保证。 */
  uint32_t settling_ms;
  /* 窗口内允许的电压跨度，1～full_uv-empty_uv 微伏。 */
  uint32_t stable_span_uv;
  /* 1～100 个百分点的下降迟滞；消除量化抖动，不补偿电池内阻。 */
  uint32_t hysteresis_percent;
} hap_battery_voltage_estimator_config_t;

#define HAP_BATTERY_VOLTAGE_ESTIMATOR_CONFIG_INITIALIZER(empty_, full_, ms_, span_, hysteresis_) \
  {(uint32_t)sizeof(hap_battery_voltage_estimator_config_t),                  \
   HAP_BATTERY_VOLTAGE_ESTIMATOR_CONFIG_VERSION, (empty_), (full_),           \
   (ms_), (span_), (hysteresis_)}

/* 软件对象由 Composition 独占，串行 create/update/destroy，无任务或硬件资源。 */
hap_status_t hap_bootstrap_battery_voltage_estimator_create(
    const hap_battery_voltage_estimator_config_t *config,
    hap_battery_voltage_estimator_t **out_estimator);
/*
 * sample 是本次 read 的新样本；调用者不得把上次估算后的 sample 重新作为输入。
 * discharge_observation_allowed 仅允许 0/1。只有板级 Owner 已确认当前为同一电池
 * 的无输入供电放电观测时才传 1；未知、外部供电、充电、读失败都传 0，不能由电压
 * 猜测此门控。该参数不修改 sample 的 presence/charge_state，也不代替电源 Owner。
 * 每次调用先将 sample.percentage 清为未知；0/无有效电压/时间中断会丢弃旧估算。
 * 需连续适用、时间递增、相邻间隔不超过 settling_ms，且窗口电压跨度不超限才发布。
 * 电压突变先转未知并重新等待窗口，避免把供电切换或负载阶跃立即解释为容量变化。
 * 同一连续放电阶段首次发布后不升高，下降至少达到迟滞阈值才更新（0%始终允许）。
 * HAP_OK + 未知表示尚不适合估算；100仍只是映射上限。调用方应显示“估算待稳定”
 * 或“供电状态不适用”，不能把未知画成0或保留为当前电量。不要覆盖硬件SOC样本。
 */
hap_status_t hap_bootstrap_battery_voltage_estimator_update(
    hap_battery_voltage_estimator_t *estimator, hap_battery_sample_t *sample,
    uint32_t discharge_observation_allowed);
void hap_bootstrap_battery_voltage_estimator_destroy(
    hap_battery_voltage_estimator_t *estimator);

hap_status_t hap_bootstrap_battery_start(
    hap_battery_t *battery);
hap_status_t hap_bootstrap_battery_activate(
    hap_battery_t *battery);
hap_status_t hap_bootstrap_battery_quiesce(
    hap_battery_t *battery);
hap_status_t hap_bootstrap_battery_stop(
    hap_battery_t *battery);
hap_status_t hap_bootstrap_battery_destroy(
    hap_battery_t *battery);

#ifdef __cplusplus
}
#endif

#endif
