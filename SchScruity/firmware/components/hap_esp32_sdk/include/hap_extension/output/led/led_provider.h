/*
 * LED Provider SPI —— Extension 层：LED 硬件后端实现接口
 *
 * 面向实现 LED Provider 的平台/第三方开发者，不面向 Product。
 * 定义 RGB 帧结构和 Provider Ops。
 */
#ifndef HAP_EXTENSION_OUTPUT_LED_PROVIDER_H
#define HAP_EXTENSION_OUTPUT_LED_PROVIDER_H

#include <stdint.h>

#include <hap/error.h>
#include <hap/output/led/led.h>
#include <hap_bootstrap/output/led/led_runtime.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_LED_RGB_FRAME_VERSION UINT32_C(1)
#define HAP_LED_PROVIDER_OPS_VERSION UINT32_C(2)
#define HAP_LED_PROVIDER_CONFIG_VERSION UINT32_C(1)
#define HAP_LED_PROVIDER_ID_MAX_BYTES UINT32_C(95)

/* brightness 已由 Framework 合入三个通道；Provider 只做物理格式转换和写入。 */
typedef struct {
  uint32_t size;
  uint32_t version;
  uint32_t red;
  uint32_t green;
  uint32_t blue;
} hap_led_rgb_frame_t;

#define HAP_LED_RGB_FRAME_INITIALIZER                                         \
  {(uint32_t)sizeof(hap_led_rgb_frame_t), HAP_LED_RGB_FRAME_VERSION,          \
   UINT32_C(0), UINT32_C(0), UINT32_C(0)}

/*
 * 生命周期函数由 Composition Owner 串行调用；write_rgb 只会由 LED Runtime
 * 唯一任务调用。write_rgb 必须遵守有限 timeout，返回后不得继续该帧的硬件写入。
 * Provider 不实现闪烁、不保存产品状态，也不暴露任何平台 SDK 类型。
 */
typedef struct {
  uint32_t size;
  uint32_t version;
  hap_status_t (*start)(void *provider_context);
  hap_status_t (*activate)(void *provider_context);
  hap_status_t (*write_rgb)(void *provider_context,
                            const hap_led_rgb_frame_t *frame,
                            uint32_t timeout_ms);
  hap_status_t (*quiesce)(void *provider_context);
  hap_status_t (*stop)(void *provider_context);
  hap_status_t (*destroy)(void *provider_context);
  /* 可选批量提交，仅 Runtime worker 调用。必须先验证所有 context 属于
   * 同一物理后端及不同区域，再更新完整帧并仅刷新一次；不支持返回
   * UNSUPPORTED 且不能写硬件。失败不得遗留待提交帧。超时/完成屏障
   * 与 write_rgb 相同。v2 扩展需重新编译 Provider，不兼容旧二进制。 */
  hap_status_t (*write_rgb_batch)(void *const *contexts,
                                 const hap_led_rgb_frame_t *frames,
                                 uint32_t count, uint32_t timeout_ms);
} hap_led_provider_ops_t;

#define HAP_LED_PROVIDER_OPS_INITIALIZER(start_, activate_, write_rgb_,       \
                                         quiesce_, stop_, destroy_)            \
  {(uint32_t)sizeof(hap_led_provider_ops_t), HAP_LED_PROVIDER_OPS_VERSION,    \
   (start_), (activate_), (write_rgb_), (quiesce_), (stop_), (destroy_), 0}

typedef struct {
  uint32_t size;
  uint32_t version;
  /* 点分段标识，只允许字母、数字、下划线和连字符；由 Framework 深拷贝。 */
  const char *provider_id;
  hap_led_provider_ops_t ops;
  void *provider_context;
} hap_led_provider_config_t;

#define HAP_LED_PROVIDER_CONFIG_INITIALIZER(provider_id_, ops_, context_)     \
  {(uint32_t)sizeof(hap_led_provider_config_t),                               \
   HAP_LED_PROVIDER_CONFIG_VERSION, (provider_id_), (ops_), (context_)}

/*
 * 创建失败时 provider_context 仍归工厂；创建成功后由
 * hap_bootstrap_led_destroy 调用 ops.destroy 释放 Provider Context。
 */
hap_status_t hap_led_provider_create(
    hap_led_runtime_t *runtime, const hap_led_provider_config_t *config,
    hap_led_t **out_led);

#ifdef __cplusplus
}
#endif

#endif
