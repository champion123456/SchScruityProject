/* RTC —— Product API 层：日历时间读取与 UTC 校时。 */
#ifndef HAP_RTC_H
#define HAP_RTC_H

#include <stdint.h>
#include <hap/error.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_RTC_TIME_VERSION UINT32_C(1)
#define HAP_RTC_DEFAULT_GMT_OFFSET_MINUTES INT32_C(480)
#define HAP_RTC_MIN_GMT_OFFSET_MINUTES (-INT32_C(720))
#define HAP_RTC_MAX_GMT_OFFSET_MINUTES INT32_C(840)

typedef struct hap_rtc hap_rtc_t;

typedef struct {
  uint32_t size;
  uint32_t version;
  /* 公历年份 1..9999；month 1..12，day 必须在当月有效。 */
  int32_t year;
  uint32_t month;
  uint32_t day;
  /* 24 小时制：hour 0..23，minute/second 0..59，不表示闰秒。 */
  uint32_t hour;
  uint32_t minute;
  uint32_t second;
  /* 0=周日，1=周一，…，6=周六；Framework 根据日期计算。 */
  uint32_t weekday;
  /* 相对于 UTC 的固定分钟偏移，范围 -720..840；不应用夏令时。 */
  int32_t gmt_offset_minutes;
} hap_rtc_time_t;

/* 初始化结构元数据及零值；设置时间前还需填写合法的年月日。 */
#define HAP_RTC_TIME_INITIALIZER                                             \
  {(uint32_t)sizeof(hap_rtc_time_t), HAP_RTC_TIME_VERSION, INT32_C(0),        \
   UINT32_C(0), UINT32_C(0), UINT32_C(0), UINT32_C(0), UINT32_C(0),           \
   UINT32_C(0), INT32_C(0)}

/*
 * 默认按 GMT+8/UTC+8（+480 分钟）返回日历时间，时间源始终保持 UTC。
 * out_time 必须先初始化 size/version；size 可大于当前结构，成功时保留
 * 调用方 size，只填写当前版本字段。任意失败均保持 out_time 全部内容不变。
 * 仅在 start 成功后由普通任务调用；同一实例的读取和校时串行执行，禁止 ISR
 * 或 Provider 回调重入。未校准时返回 INVALID_STATE；坏 Provider 数据返回
 * PROVIDER；偏移导致年份越出 1..9999 时返回 INVALID_ARGUMENT。
 */
hap_status_t hap_rtc_get_time(hap_rtc_t *rtc, hap_rtc_time_t *out_time);

/*
 * 按指定固定分钟偏移读取；范围 -720..840，支持 +330、+345 等非整小时偏移。
 * 不改变系统 TZ、单调时钟或时间源。其他输出、并发和错误语义同 get_time。
 */
hap_status_t hap_rtc_get_time_in_timezone(
    hap_rtc_t *rtc, int32_t gmt_offset_minutes, hap_rtc_time_t *out_time);

/*
 * 校准 UTC 时间源：utc_time 必须有合法 size/version、公历日期和时分秒，
 * gmt_offset_minutes 必须为 0；weekday 忽略，由 Framework 重算后交给 Provider。
 * 不修改输入，生命周期及并发限制同 get_time。只读 Provider 返回 UNSUPPORTED；
 * 底层写入失败原样返回，不能据此假定硬件完全未变更。
 */
hap_status_t hap_rtc_set_time_utc(hap_rtc_t *rtc,
                                const hap_rtc_time_t *utc_time);

#ifdef __cplusplus
}
#endif
#endif
