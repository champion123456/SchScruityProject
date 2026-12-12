/*
 * Raw Touch Bootstrap —— Composition 层创建 Touch 对象并驱动其生命周期。
 * 产品代码不使用本头文件；只有 Composition（组装层）可以包含。
 */
#ifndef HAP_BOOTSTRAP_INPUT_TOUCH_H
#define HAP_BOOTSTRAP_INPUT_TOUCH_H

#include <stdint.h>

#include <hap/error.h>
#include <hap/input/touch.h>
#include <hap_extension/input/touch/provider.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_TOUCH_CONFIG_VERSION UINT32_C(1)
#define HAP_TOUCH_ID_MAX_BYTES UINT32_C(95) /* touch_id 最大字节数（含结尾 NUL） */
#define HAP_TOUCH_DEFAULT_EVENT_QUEUE_CAPACITY UINT32_C(32) /* 默认有界事件队列容量 */

/*
 * Touch 创建配置：声明产品逻辑 Surface、Runtime 容量和 Provider。
 *
 * 所有权规则：create 成功时 provider 移交给 Touch；create 失败时 provider
 * 仍归 Composition 所有。provider 指针和 config 内容仅在 create 调用期间
 * 被借用（touch_id 会被拷贝）。
 */
typedef struct {
  uint32_t size;
  uint32_t version;
  const char *touch_id;              /* 稳定 ID，create 时拷贝 */
  uint32_t surface_width;            /* 产品逻辑 Surface 宽，必须非零 */
  uint32_t surface_height;           /* 产品逻辑 Surface 高，必须非零 */
  uint32_t requested_contact_count;  /* 请求的最大并发触点数，必须非零 */
  uint32_t event_queue_capacity;     /* 有界事件队列容量，必须非零 */
  uint32_t callback_task_stack_size_bytes; /* 回调任务栈大小，0 表示平台默认 */
  hap_touch_provider_t *provider;    /* 已构造好的 Provider，成功后移交 */
} hap_touch_config_t;

#define HAP_TOUCH_CONFIG_INITIALIZER(touch_id_, width_, height_, contacts_,   \
                                     provider_)                               \
  {(uint32_t)sizeof(hap_touch_config_t), HAP_TOUCH_CONFIG_VERSION,            \
   (touch_id_), (width_), (height_), (contacts_),                             \
   HAP_TOUCH_DEFAULT_EVENT_QUEUE_CAPACITY, UINT32_C(0), (provider_)}

/*
 * 创建 Touch 对象：校验 Provider 能力、配置逻辑 Surface、拷贝 touch_id。
 * 不启动硬件，也不产生任何产品回调。
 * requested_contact_count 和所有尺寸/容量参数必须非零。
 */
hap_status_t hap_bootstrap_touch_create(const hap_touch_config_t *config,
                                        hap_touch_t **out_touch);

/*
 * Touch 生命周期由 Composition Owner 串行驱动：
 *
 *   create -> set_handler -> start -> activate -> quiesce -> stop
 *          -> 再次 start 或 destroy
 *
 * 语义：
 * - start：接受 CREATED 或 STOPPED 状态。每次 start 产生新的非零
 *   generation，并在启动 Provider 前挂上新的 Event Sink；
 * - activate：打开事件入口，开始向产品回调投递事件；
 * - quiesce：停止接收新的 Provider 事件，取消所有活跃触点，并且只在
 *   所有产品回调都执行完毕后才返回（回调屏障）；
 * - stop：释放本轮 start 申请的资源；
 * - destroy：只接受 CREATED 或 STOPPED 状态。
 *
 * 禁止在产品 Handler 或 Provider 回调内部调用这些生命周期函数。
 */
hap_status_t hap_bootstrap_touch_start(hap_touch_t *touch);
hap_status_t hap_bootstrap_touch_activate(hap_touch_t *touch);
hap_status_t hap_bootstrap_touch_quiesce(hap_touch_t *touch);
hap_status_t hap_bootstrap_touch_stop(hap_touch_t *touch);
hap_status_t hap_bootstrap_touch_destroy(hap_touch_t *touch);

#ifdef __cplusplus
}
#endif

#endif
