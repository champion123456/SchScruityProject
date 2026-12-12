/*
 * Display Device Provider SPI —— Extension 层：显示硬件后端实现接口
 *
 * 面向实现显示 Provider 的平台/第三方开发者，不面向 Product。
 * 定义显示设备信息、传输缓冲区和 Device Provider Ops。
 */
#ifndef HAP_EXTENSION_OUTPUT_DISPLAY_DEVICE_PROVIDER_H
#define HAP_EXTENSION_OUTPUT_DISPLAY_DEVICE_PROVIDER_H

#include <stddef.h>
#include <stdint.h>

#include <hap/error.h>
#include <hap_extension/output/display/pixel_types.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_DISPLAY_DEVICE_PROVIDER_OPS_VERSION UINT32_C(2)
#define HAP_DISPLAY_DEVICE_PROVIDER_CONFIG_VERSION UINT32_C(2)
#define HAP_DISPLAY_DEVICE_PROVIDER_ID_MAX_BYTES UINT32_C(95)
typedef struct hap_display_device_provider hap_display_device_provider_t;

/*
 * 生命周期由 Display 管理。start/首次 get_info/Buffer 管理/stop/destroy
 * 属于 Composition；运行期 Ops 在 Provider 自己的执行上下文串行调用，
 * 不在共享 Display Runtime 中直接执行，也不与 Composition 并发。
 * get_info 的设备几何信息在 start 到 stop 之间保持不变，由 Framework 缓存。
 * activate 表示开启物理输出；未声明暗态预传输时，只有 ACTIVE 可提交像素。
 * 需要暗态预传输的设备使用 display_device_control.h 的 prepare_transfer 扩展；
 * 不得按 View/Scene 模式重新解释 activate。Provider 只持有 Panel、Bus、电源控制
 * 和物理传输，不得理解文本、素材名、动画或 Product 状态。
 *
 * Ops 的成功返回确认该控制操作已完成；不支持返回成功后再改变输出。
 * activate/set_power 失败或调用方等待超时后，Facade 进入 FAULTED，
 * 输出未知，禁止继续提交或原地重试控制，仅允许查询、wait_idle/quiesce。
 * 超时不取消正在执行的 Ops；后续 quiesce 必须先越过该调用的完成屏障。
 * quiesce 必须容忍控制部分完成及重复调用；成功确认 OFF，并结束全部传输
 * 和 completion。失败保留资源，允许重试；成功后才能 stop/destroy。
 * create 只复制配置并接管 context，不启动执行任务或分配运行期队列与栈。
 * start 完成设备初始化、信息验证及执行资源准备；任务栈使用 OSAL 平台默认值。
 * 信息验证或执行资源准备失败后若 stop 回滚未完成，保留 STARTED，
 * Owner 必须重试 stop。stop 失败保留调用前状态与未释放资源，允许重试。
 * stop 越过任务退出屏障并释放执行资源，再停止设备；成功后不保留任务、
 * 队列或栈。停止过程中已释放的资源不会重新创建；仅允许查询缓存信息及
 * 重试 stop，禁止控制、等待或恢复运行。下一次成功 start 重新准备执行资源。
 * STARTED/QUIESCED 中 wait_idle 超时且仍有未完成 Ops 时进入 FAULTED，
 * 禁止释放 Buffer。ACTIVE/TRANSFER_READY 的传输失败由 Display 执行收尾。
 * Owner 在 quiesce 前关闭提交源；屏障期间及成功后不得再提交像素。
 * start/stop/destroy 由 Composition 管理，不属于 Product 操作的超时预算。
 * Completion 可与 Ops 并发；它不能调用这些串行控制/等待/生命周期入口。
 */
typedef struct {
  uint32_t size;
  uint32_t version;
  hap_status_t (*start)(void *provider_context);
  hap_status_t (*get_info)(void *provider_context,
                           hap_display_device_info_t *out_info);
  hap_status_t (*allocate_transfer_buffer)(void *provider_context,
                                           size_t buffer_bytes,
                                           void **out_buffer);
  hap_status_t (*release_transfer_buffer)(void *provider_context,
                                          void *buffer);
  hap_status_t (*activate)(void *provider_context);
  /* HAP_OK accepts pixels and requires exactly one completion, synchronously
   * before return or later in task/ISR context. A rejected submission invokes
   * no completion and retains no pixels/context. Accepted pixels and callback
   * context remain borrowed until completion returns, including on transfer
   * failure; they must not be reused or freed before that barrier. */
  hap_status_t (*submit_region)(void *provider_context,
                                const hap_display_rect_t *rect,
                                hap_display_pixel_format_t pixel_format,
                                const void *pixels, size_t pixel_bytes,
                                hap_display_submit_completion_fn completion,
                                void *completion_context);
  /* HAP_OK guarantees every accepted transfer AND its completion have returned.
   * Timeout/failure neither cancels transfers nor ends their borrows. Preserve
   * resources and retry this barrier before release/stop/destroy. */
  hap_status_t (*wait_idle)(void *provider_context, uint32_t timeout_ms);
  hap_status_t (*set_power)(void *provider_context, uint32_t enabled);
  hap_status_t (*quiesce)(void *provider_context);
  hap_status_t (*stop)(void *provider_context);
  hap_status_t (*destroy)(void *provider_context);
} hap_display_device_provider_ops_t;

#define HAP_DISPLAY_DEVICE_PROVIDER_OPS_INITIALIZER(                            \
    start_, get_info_, allocate_buffer_, release_buffer_, activate_,            \
    submit_region_, wait_idle_, set_power_, quiesce_, stop_, destroy_)          \
  {(uint32_t)sizeof(hap_display_device_provider_ops_t),                        \
   HAP_DISPLAY_DEVICE_PROVIDER_OPS_VERSION,                                    \
   (start_),                                                                   \
   (get_info_),                                                                \
   (allocate_buffer_),                                                         \
   (release_buffer_),                                                          \
   (activate_),                                                                \
   (submit_region_),                                                           \
   (wait_idle_),                                                               \
   (set_power_),                                                               \
   (quiesce_),                                                                 \
   (stop_),                                                                    \
   (destroy_)}

typedef struct {
  uint32_t size;
  uint32_t version;
  const char *provider_id;
  hap_display_device_provider_ops_t ops;
  void *provider_context;
} hap_display_device_provider_config_t;

#define HAP_DISPLAY_DEVICE_PROVIDER_CONFIG_INITIALIZER(provider_id_, ops_,     \
                                                       context_)               \
  {(uint32_t)sizeof(hap_display_device_provider_config_t),                     \
   HAP_DISPLAY_DEVICE_PROVIDER_CONFIG_VERSION, (provider_id_), (ops_),         \
   (context_)}

hap_status_t hap_display_device_provider_create(
    const hap_display_device_provider_config_t *config,
    hap_display_device_provider_t **out_provider);
hap_status_t
hap_display_device_provider_start(hap_display_device_provider_t *provider);
hap_status_t
hap_display_device_provider_get_info(hap_display_device_provider_t *provider,
                                     hap_display_device_info_t *out_info);
/*
 * Display Runtime 通过 Provider 申请满足物理传输约束的临时 Buffer，例如 ESP32 的
 * DMA-capable internal memory。Buffer 必须在 Provider stop 前归还。
 */
hap_status_t hap_display_device_provider_allocate_transfer_buffer(
    hap_display_device_provider_t *provider, size_t buffer_bytes,
    void **out_buffer);
hap_status_t hap_display_device_provider_release_transfer_buffer(
    hap_display_device_provider_t *provider, void *buffer);
/*
 * 带 timeout_ms 的 Facade 入口按整个调用的有限预算等待（1..UINT32_MAX-1）。
 * 超时保留 Provider、在途请求与 Buffer 的所有权，迟到结果不恢复运行状态；
 * quiesce 是包括迟到控制操作在内的重试屏障。只有该屏障成功后方可释放资源。
 * Facade submit_region 非阻塞接收并复制 rect；成功接收后，即使 Ops 随后
 * 拒绝，也通过且仅通过 completion 报告结果。pixels/context 借用到回调返回。
 */
hap_status_t
hap_display_device_provider_activate(hap_display_device_provider_t *provider,
                                      uint32_t timeout_ms);
hap_status_t hap_display_device_provider_submit_region(
    hap_display_device_provider_t *provider, const hap_display_rect_t *rect,
    hap_display_pixel_format_t pixel_format, const void *pixels,
    size_t pixel_bytes, hap_display_submit_completion_fn completion,
    void *completion_context);
hap_status_t
hap_display_device_provider_wait_idle(hap_display_device_provider_t *provider,
                                      uint32_t timeout_ms);
hap_status_t
hap_display_device_provider_set_power(hap_display_device_provider_t *provider,
                                      uint32_t enabled, uint32_t timeout_ms);
hap_status_t
hap_display_device_provider_quiesce(hap_display_device_provider_t *provider,
                                     uint32_t timeout_ms);
hap_status_t
hap_display_device_provider_stop(hap_display_device_provider_t *provider);
hap_status_t
hap_display_device_provider_destroy(hap_display_device_provider_t *provider);

#ifdef __cplusplus
}
#endif

#endif
