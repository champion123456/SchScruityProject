/* RTC Provider SPI —— Extension 层：可替换的 UTC 日历时间源。 */
#ifndef HAP_EXTENSION_RTC_PROVIDER_H
#define HAP_EXTENSION_RTC_PROVIDER_H

#include <hap/rtc.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_RTC_PROVIDER_OPS_VERSION UINT32_C(1)
#define HAP_RTC_PROVIDER_CONFIG_VERSION UINT32_C(1)
#define HAP_RTC_PROVIDER_ID_MAX_BYTES UINT32_C(95)

/*
 * Framework 通过 OSAL mutex 串行调用同一实例的全部回调；回调不得重入该实例。
 * start/read/write/stop 必须有界返回。start 失败须回滚为可重试状态；stop 成功
 * 是硬件访问屏障，失败必须保留资源供重试。destroy 失败须保留 context 和资源，
 * 成功才消费 context。除 write_utc 外所有回调必填。
 */
typedef struct {
  uint32_t size;
  uint32_t version;
  hap_status_t (*start)(void *provider_context);
  /*
   * 输出完整合法 UTC（offset=0）与原有 size/version，Framework 忽略并重算
   * weekday。未校准返回 INVALID_STATE，不得伪造有效日期；输出缓冲仅本次有效。
   */
  hap_status_t (*read_utc)(void *provider_context, hap_rtc_time_t *out_time);
  /* 可为 NULL 表示只读；输入是 Framework 验证并重算 weekday 的 UTC 临时值。 */
  hap_status_t (*write_utc)(void *provider_context,
                           const hap_rtc_time_t *utc_time);
  hap_status_t (*stop)(void *provider_context);
  hap_status_t (*destroy)(void *provider_context);
} hap_rtc_provider_ops_t;

#define HAP_RTC_PROVIDER_OPS_INITIALIZER(start_, read_, write_, stop_,        \
                                        destroy_)                           \
  {(uint32_t)sizeof(hap_rtc_provider_ops_t), HAP_RTC_PROVIDER_OPS_VERSION,    \
   (start_), (read_), (write_), (stop_), (destroy_)}

typedef struct {
  uint32_t size;
  uint32_t version;
  /* 点分段标识只允许字母、数字、下划线和连字符，最长 95 字节；Framework 深拷贝。 */
  const char *provider_id;
  hap_rtc_provider_ops_t ops;
  void *provider_context;
} hap_rtc_provider_config_t;

#define HAP_RTC_PROVIDER_CONFIG_INITIALIZER(provider_id_, ops_, context_)    \
  {(uint32_t)sizeof(hap_rtc_provider_config_t),                              \
   HAP_RTC_PROVIDER_CONFIG_VERSION, (provider_id_), (ops_), (context_)}

/*
 * passive create 只分配 Framework 状态，不访问 Provider/硬件。配置与 ops
 * 按当前版本复制，支持更大的 size，未知 version 返回 UNSUPPORTED。
 * context 不可为 NULL；成功后归 Framework 所有，失败不消费，out_rtc 清为 NULL。
 * 配置、ops 和 provider_id 在返回后可释放；context 只由 bootstrap destroy 消费。
 */
hap_status_t hap_rtc_provider_create(const hap_rtc_provider_config_t *config,
                                   hap_rtc_t **out_rtc);

#ifdef __cplusplus
}
#endif
#endif
