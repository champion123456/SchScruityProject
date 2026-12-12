#ifndef HAP_EXTENSION_INPUT_BUTTON_GESTURE_PROVIDER_H
#define HAP_EXTENSION_INPUT_BUTTON_GESTURE_PROVIDER_H

/*
 * ButtonGesture Provider SPI。
 *
 * 该文件面向实现 Provider 的 Platform/第三方开发者，不面向 Product。
 * Provider 封装完整的厂商按钮库或产品自定义实现，负责按键采样、消抖和
 * 手势识别，再通过本 SPI 向 HAP 提交标准化 Gesture。Framework 本身不提供
 * Standard Button 实现。SPI 只使用与平台无关的 C 类型。
 */

#include <stdint.h>

#include <hap/error.h>
#include <hap/input/button/gesture.h>
#include <hap_bootstrap/input/action_mapper.h>
#include <hap_bootstrap/input/runtime.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_BUTTON_GESTURE_PROVIDER_EVENT_VERSION UINT32_C(2)
#define HAP_BUTTON_GESTURE_PROVIDER_OPS_VERSION UINT32_C(2)
#define HAP_BUTTON_GESTURE_PROVIDER_CONFIG_VERSION UINT32_C(2)

typedef void (*hap_button_gesture_provider_work_fn)(void *user_data);

/*
 * Provider 识别出的标准化事件。event_id 由 Framework 在 emit 时统一分配，
 * Provider 不填。所有指针均为借用，只要求在 emit 同步调用返回前有效。
 */
typedef struct {
  uint32_t size;
  uint32_t version;
  const char *gesture_id;
  hap_input_phase_t phase;
  const char *const *source_button_ids;
  uint32_t source_button_count;
  const char *primary_button_id;
  uint32_t press_count;
  uint64_t started_at_us;
  uint64_t occurred_at_us;
  uint64_t duration_us;
  hap_status_t status;
} hap_button_gesture_provider_event_t;

#define HAP_BUTTON_GESTURE_PROVIDER_EVENT_INITIALIZER                          \
  {(uint32_t)sizeof(hap_button_gesture_provider_event_t),                      \
   HAP_BUTTON_GESTURE_PROVIDER_EVENT_VERSION, NULL, UINT32_C(0), NULL,         \
   UINT32_C(0), NULL, UINT32_C(0), UINT64_C(0), UINT64_C(0), UINT64_C(0),      \
   HAP_OK}

/*
 * 生命周期回调由同一个 Composition Owner 串行调用，Provider 必须遵守：
 * - start 只准备状态，不产生事件；
 * - activate 打开事件源，调用前 Input Runtime 已启动；
 * - quiesce 返回后不再提交新工作，但先前提交的工作仍会被 Runtime 排空；
 * - stop 在 Runtime 停止形成回调屏障后释放运行期资源。
 *
 * Provider 必须在厂商回调中通过 submit 把工作转入 Input Runtime，再从
 * Runtime 上下文调用 emit；不得从厂商任务或 ISR 直接 emit。
 */
typedef struct {
  uint32_t size;
  uint32_t version;
  hap_status_t (*start)(void *provider_context);
  hap_status_t (*activate)(void *provider_context);
  hap_status_t (*quiesce)(void *provider_context);
  hap_status_t (*stop)(void *provider_context);
  hap_status_t (*destroy)(void *provider_context);
} hap_button_gesture_provider_ops_t;

#define HAP_BUTTON_GESTURE_PROVIDER_OPS_INITIALIZER(                           \
    start_, activate_, quiesce_, stop_, destroy_)                             \
  {(uint32_t)sizeof(hap_button_gesture_provider_ops_t),                        \
   HAP_BUTTON_GESTURE_PROVIDER_OPS_VERSION, (start_), (activate_),             \
   (quiesce_), (stop_), (destroy_)}

/* descriptors 及其字符串在 create 返回前被 Framework 深拷贝。 */
typedef struct {
  uint32_t size;
  uint32_t version;
  const char *provider_id;
  const hap_button_gesture_descriptor_t *descriptors;
  uint32_t descriptor_count;
  hap_button_gesture_provider_ops_t ops;
  void *provider_context;
} hap_button_gesture_provider_config_t;

#define HAP_BUTTON_GESTURE_PROVIDER_CONFIG_INITIALIZER(                       \
    provider_id_, descriptors_, descriptor_count_, ops_, context_)            \
  {(uint32_t)sizeof(hap_button_gesture_provider_config_t),                     \
   HAP_BUTTON_GESTURE_PROVIDER_CONFIG_VERSION, (provider_id_), (descriptors_), \
   (descriptor_count_), (ops_), (context_)}

/*
 * Provider factory 在分配并初始化 provider_context 后调用 create。创建失败时
 * context 仍归 Provider factory，Framework 不会调用 destroy；创建成功后由
 * hap_bootstrap_button_gesture_destroy 调用 ops.destroy 释放它。
 */
hap_status_t hap_button_gesture_provider_create(
    hap_input_runtime_t *runtime, hap_input_action_mapper_t *mapper,
    const hap_button_gesture_provider_config_t *config,
    hap_button_gesture_t **out_gesture);

/*
 * emit 必须在 Input Runtime 工作函数中调用；调用返回前事件会同步
 * 经过 InputAction 到达 Product，调用方不得从任意厂商线程直接调用它。
 */
hap_status_t hap_button_gesture_provider_emit(
    hap_button_gesture_t *gesture,
    const hap_button_gesture_provider_event_t *event);

/*
 * 厂商普通任务的非阻塞桥接入口，不可从 ISR 调用。成功后 Framework 接管这次
 * work 调度，但 user_data 的释放责任仍由 Provider 的 work 函数承担；失败时
 * work 不会执行，Provider 必须立即回收或复用 user_data。
 */
hap_status_t hap_button_gesture_provider_submit(
    hap_button_gesture_t *gesture,
    hap_button_gesture_provider_work_fn work, void *user_data);

#ifdef __cplusplus
}
#endif

#endif
