/*
 * Input Runtime —— Composition 层：输入域唯一执行器
 *
 * 创建并管理输入子系统的共享串行任务。
 */
#ifndef HAP_BOOTSTRAP_INPUT_RUNTIME_H
#define HAP_BOOTSTRAP_INPUT_RUNTIME_H

#include <stdint.h>

#include <hap/error.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_INPUT_RUNTIME_CONFIG_VERSION UINT32_C(1)

/*
 * 输入域唯一执行器。该类型只供固定 Bootstrap 和生成的 Composition 使用，
 * Product Behavior 不得创建、启动或停止它。
 */
typedef struct hap_input_runtime hap_input_runtime_t;

typedef struct {
  uint32_t size;
  uint32_t version;
  uint32_t queue_capacity;        /* 待处理输入工作的最大数量，必须非零 */
  /* 0 表示使用 Platform 验证默认，必须承载得起 Input 事件处理调用链，
   * 不得回退到仅够创建任务的最小栈 */
  uint32_t task_stack_size_bytes;
} hap_input_runtime_config_t;

#define HAP_INPUT_RUNTIME_CONFIG_INITIALIZER(queue_capacity_, stack_bytes_)    \
  {(uint32_t)sizeof(hap_input_runtime_config_t),                               \
   HAP_INPUT_RUNTIME_CONFIG_VERSION, (queue_capacity_), (stack_bytes_)}

/*
 * 生命周期由 Composition Owner 串行调用。
 *
 * start 创建输入域唯一任务并开始接收工作；stop 先拒绝新工作，再等待此前已经
 * 接受的工作按顺序处理完成，最后等待任务退出。stop 成功返回即构成整条输入
 * 流水线的回调屏障。Runtime 支持从 STOPPED 再次 start。
 *
 * destroy 只接受 CREATED 或 STOPPED 状态。所有借用 Runtime 的输入能力必须先
 * 销毁。任何生命周期函数都不能从 Input Runtime 的处理函数中调用。
 */
hap_status_t
hap_bootstrap_input_runtime_create(const hap_input_runtime_config_t *config,
                                   hap_input_runtime_t **out_runtime);
hap_status_t hap_bootstrap_input_runtime_start(hap_input_runtime_t *runtime);
hap_status_t hap_bootstrap_input_runtime_stop(hap_input_runtime_t *runtime);
hap_status_t hap_bootstrap_input_runtime_destroy(hap_input_runtime_t *runtime);

#ifdef __cplusplus
}
#endif

#endif
