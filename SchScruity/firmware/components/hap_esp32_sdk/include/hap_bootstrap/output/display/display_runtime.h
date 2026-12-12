/*
 * Display Runtime Bootstrap —— Composition 层：显示域执行器
 *
 * 创建并管理显示子系统的共享串行任务。一个 Runtime 可驱动多个 Display。
 */
#ifndef HAP_BOOTSTRAP_OUTPUT_DISPLAY_RUNTIME_H
#define HAP_BOOTSTRAP_OUTPUT_DISPLAY_RUNTIME_H

#include <stdint.h>

#include <hap/error.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_DISPLAY_RUNTIME_CONFIG_VERSION UINT32_C(1)

typedef struct hap_display_runtime hap_display_runtime_t;

typedef struct {
  uint32_t size;
  uint32_t version;
  /*
   * 可同时等待处理的 Display 命令数量，必须大于 0。Scene 像素不复制进队列，
   * 但每个已接受 Scene 都占用有界的元数据和字符串内存；普通单屏产品通常使用
   * 默认值 4，频繁并发更新时再依据背压观测调整。
   */
  uint32_t queue_capacity;
  /* Runtime Worker 的栈大小；0 表示使用 Platform 默认值。 */
  uint32_t task_stack_size_bytes;
  /*
   * Runtime 调用 Renderer present/set_power 时使用的内部最大等待时间，必须大于
   * 0 且小于 UINT32_MAX。它不是 Product hap_display_set_scene() 的调用超时，
   * 两者分别约束提交等待和实际渲染阶段。
   */
  uint32_t present_timeout_ms;
} hap_display_runtime_config_t;

#define HAP_DISPLAY_RUNTIME_CONFIG_INITIALIZER                                 \
  {(uint32_t)sizeof(hap_display_runtime_config_t),                             \
   HAP_DISPLAY_RUNTIME_CONFIG_VERSION, UINT32_C(4), UINT32_C(8192),            \
   UINT32_C(1000)}

/*
 * 创建 Display 域唯一的串行执行器。
 *
 * create 只分配队列、锁和时钟对象，不启动 Worker。配置在返回前复制，调用方可
 * 使用栈变量。out_runtime 在失败时为 NULL。版本不匹配返回
 * HAP_ERROR_UNSUPPORTED，容量或超时非法返回 HAP_ERROR_INVALID_ARGUMENT，资源
 * 分配失败返回 HAP_ERROR_NO_MEMORY 或 Platform 错误。
 */
hap_status_t
hap_bootstrap_display_runtime_create(const hap_display_runtime_config_t *config,
                                     hap_display_runtime_t **out_runtime);

/*
 * 启动 Runtime Worker。一个 Runtime 可以串行驱动多个 Display；调用前应已创建
 * 并 start 所有要使用的 Display。重复 start 或状态不允许时返回
 * HAP_ERROR_INVALID_STATE；成功后才可以 activate Display。
 */
hap_status_t
hap_bootstrap_display_runtime_start(hap_display_runtime_t *runtime);

/*
 * 停止接收新命令，排空已接管工作并等待 Worker 退出。
 *
 * Composition 必须先 quiesce 注册到该 Runtime 的全部 Display。stop 成功返回即
 * 建立 Runtime 回调屏障；失败时不得继续越过状态约束强行销毁下游对象。
 */
hap_status_t hap_bootstrap_display_runtime_stop(hap_display_runtime_t *runtime);

/*
 * 销毁已处于 created/stopped 的 Runtime。所有借用它的 Display 必须已经 destroy；
 * 否则返回 HAP_ERROR_INVALID_STATE。函数不隐式 stop，调用方仍负责完整生命周期。
 */
hap_status_t
hap_bootstrap_display_runtime_destroy(hap_display_runtime_t *runtime);

#ifdef __cplusplus
}
#endif

#endif
