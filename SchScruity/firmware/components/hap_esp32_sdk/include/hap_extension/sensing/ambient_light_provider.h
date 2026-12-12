/* Ambient Light Provider SPI —— Extension 层：可替换环境照度后端。 */
#ifndef HAP_EXTENSION_SENSING_AMBIENT_LIGHT_PROVIDER_H
#define HAP_EXTENSION_SENSING_AMBIENT_LIGHT_PROVIDER_H

#include <stdint.h>

#include <hap/error.h>
#include <hap/sensing/ambient_light.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_AMBIENT_LIGHT_PROVIDER_OPS_VERSION UINT32_C(1)
#define HAP_AMBIENT_LIGHT_PROVIDER_CONFIG_VERSION UINT32_C(1)
#define HAP_AMBIENT_LIGHT_PROVIDER_ID_MAX_BYTES UINT32_C(95)

/*
 * Framework 串行化同一 Facade 的 read；quiesce 可与阻塞 read 并发调用，必须使
 * 这些 read 有界退出并在返回 HAP_OK 前形成 Provider 屏障。每次 read 成功必须
 * 返回一个未由该 Facade 交付过的新完整样本，不得返回未知时间戳。
 */
typedef struct {
  uint32_t size;
  uint32_t version;
  hap_status_t (*start)(void *provider_context);
  hap_status_t (*activate)(void *provider_context);
  hap_status_t (*read)(void *provider_context,
                       hap_ambient_light_sample_t *out_sample,
                       uint32_t timeout_ms);
  hap_status_t (*quiesce)(void *provider_context);
  hap_status_t (*stop)(void *provider_context);
  hap_status_t (*destroy)(void *provider_context);
} hap_ambient_light_provider_ops_t;

#define HAP_AMBIENT_LIGHT_PROVIDER_OPS_INITIALIZER(                           \
    start_, activate_, read_, quiesce_, stop_, destroy_)                      \
  {(uint32_t)sizeof(hap_ambient_light_provider_ops_t),                        \
   HAP_AMBIENT_LIGHT_PROVIDER_OPS_VERSION, (start_), (activate_), (read_),    \
   (quiesce_), (stop_), (destroy_)}

typedef struct {
  uint32_t size;
  uint32_t version;
  /* 点分段标识只允许字母、数字、下划线和连字符；Framework 深拷贝。 */
  const char *provider_id;
  hap_ambient_light_provider_ops_t ops;
  void *provider_context;
} hap_ambient_light_provider_config_t;

#define HAP_AMBIENT_LIGHT_PROVIDER_CONFIG_INITIALIZER(provider_id_, ops_,    \
                                                      context_)              \
  {(uint32_t)sizeof(hap_ambient_light_provider_config_t),                    \
   HAP_AMBIENT_LIGHT_PROVIDER_CONFIG_VERSION, (provider_id_), (ops_),        \
   (context_)}

/*
 * passive create 不访问硬件。成功后 Framework 持有 provider_context，并只从
 * bootstrap destroy 调用 ops.destroy。ops.destroy 返回失败时必须保留 context
 * 及其资源，此后只允许用同一 Facade 重试 destroy；返回成功才消费 context，且
 * Framework 不会再次调用。create 失败时所有权仍归调用方。
 */
hap_status_t hap_ambient_light_provider_create(
    const hap_ambient_light_provider_config_t *config,
    hap_ambient_light_t **out_ambient_light);

#ifdef __cplusplus
}
#endif

#endif
