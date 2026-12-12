/*
 * Display Device Control — Extension 层：输出能力与暗态传输生命周期扩展。
 */
#ifndef HAP_EXTENSION_OUTPUT_DISPLAY_DEVICE_CONTROL_H
#define HAP_EXTENSION_OUTPUT_DISPLAY_DEVICE_CONTROL_H
#include <hap/output/display/display.h>
#include <hap_extension/output/display/display_device_provider.h>
#ifdef __cplusplus
extern "C" {
#endif
#define HAP_DISPLAY_DEVICE_CONTROL_CONFIG_VERSION UINT32_C(2)

typedef uint32_t hap_display_device_guarantees_t;
/* 从受控复位及 start 初始化起保持物理输出关闭。 */
#define HAP_DISPLAY_DEVICE_DARK_START UINT32_C(0x01)
/* prepare_transfer 后、activate 前可传输完整像素，并持续保持物理输出关闭。 */
#define HAP_DISPLAY_DEVICE_PRE_ACTIVATE_TRANSFER UINT32_C(0x02)
#define HAP_DISPLAY_DEVICE_GUARANTEES_ALL UINT32_C(0x03)

/*
 * 复用 Device Ops 的布局与 context；不改变 activate 的输出语义：
 * activate 开启物理输出。具备 PRE_ACTIVATE_TRANSFER 的设备增加一个独立阶段：
 *
 * start -> STARTED/dark -> prepare_transfer -> TRANSFER_READY/dark
 *       -> first-frame transfer -> activate -> ACTIVE/output-on
 *
 * 不具备该保证的设备仍由 activate 完成传输准备并开启输出；
 * prepare_transfer 返回 UNSUPPORTED，不能伪装成可暗态预传输的设备。
 * 这一差异由 Device 声明的保证决定，与 View/Scene 渲染模型无关。
 *
 * output_capabilities 必须有 OUTPUT_POWER；BRIGHTNESS 可选。
 * lifecycle_guarantees 是生命周期保证，不能用于 Product output.fields。
 * 未知位返回 UNSUPPORTED。PRE_ACTIVATE_TRANSFER 必须同时有 DARK_START，
 * 且 prepare_transfer 回调必填；未声明该保证时此回调必须 NULL。
 *
 * prepare_transfer 只准备 DMA/GRAM 写入，不开启输出，不清除已提交画面；
 * get_info、submit_region、wait_idle 在 TRANSFER_READY 合法。
 * 对声明 PRE_ACTIVATE_TRANSFER 的设备，activate 只在成功 prepare_transfer
 * 后调用，由 Display 确保开启输出前已有一帧完整内容。
 * 首次输出许可为 OFF 时保持 TRANSFER_READY；首次 ON 才调用 activate。
 * ACTIVE 下 set_power 切换输出但不撤销传输许可，关屏更新像素不能再次点亮。
 * quiesce 接受 TRANSFER_READY/ACTIVE/FAULTED，停传输且关闭输出，形成回调屏障；
 * stop 接受 STARTED/QUIESCED。释放 Buffer 仍在 STARTED/QUIESCED 执行。
 *
 * 失败后置条件（由 Device Provider Facade 管理）：
 * - 参数/状态/能力校验拒绝不调用回调，不改变原状态或输出。
 * - prepare_transfer 回调失败一律进入 FAULTED，即使实现已尝试回滚；
 *   不允许直接重试 prepare_transfer/activate，也不允许直接 stop/destroy。
 *   准备操作不得发出开启输出命令；保留全部未确认释放的资源与 Buffer。
 * - activate 回调成功进入 ACTIVE，确认输出已开启；回调失败进入 FAULTED，
 *   物理输出记为未知，不假定已关闭，也不允许再次 activate。
 * - set_power/set_brightness 回调成功保持调用前生命周期状态，分别确认输出
 *   开关或接受亮度目标。任一回调失败均进入 FAULTED，物理输出记为未知；
 *   不保证失败操作未部分生效，也不允许原地重试输出控制。此规则同样适用于
 *   OFF、暗屏亮度更新及 STARTED 中的初始亮度设置。失败亮度目标不提交，
 *   不保留为待重试请求；最后成功接受的目标仅作历史记录，不证明实际亮度。
 * - FAULTED 只允许能力/信息查询、wait_idle 与 quiesce。quiesce 回调必须容忍
 *   prepare_transfer/activate/输出控制部分完成，包括尚未准备传输时的亮度
 *   失败，并可重复收尾；成功确认输出 OFF、
 *   在途传输与 completion 全部结束后进入 QUIESCED。失败保持 FAULTED，
 *   输出记为未知，Owner 保留句柄并重试 quiesce，不能释放借用资源。
 * - 未激活的 STARTED 或已完成收尾的 QUIESCED 均可归还 Buffer，随后
 *   stop -> STOPPED。stop 回调失败保持调用前的 STARTED 或 QUIESCED，
 *   保留未释放资源并允许从该状态重试 stop；已释放部分不得重复释放。
 *   停止未完成时不得恢复运行或 destroy；恢复运行必须 stop 成功后 start。
 * - base.ops.release_transfer_buffer 成功才结束该 Buffer 的借用；失败必须
 *   保留该 Buffer 的有效指针与借用关系，允许以同一指针重试，不改变 Device
 *   的 STARTED/QUIESCED 状态。已经实际释放的 Buffer 必须返回 HAP_OK，
 *   不能释放后再返回失败；全部 Buffer 归还成功前不得调用 Device stop。
 *
 * BRIGHTNESS 存在时 set_brightness 必填，否则必须 NULL；范围 0..100。
 * 在 STARTED/TRANSFER_READY/ACTIVE 中接受逻辑目标；关屏时不得发出开启输出命令。
 *
 * Provider 执行上下文串行执行 prepare_transfer、activate、输出控制和 quiesce；
 * 超时与迟到操作遵循 Device Provider Facade 的完成屏障契约。
 * Composition 在 Runtime 启动前 start、停止后 stop/destroy。回调使用
 * base.provider_context；base/id/控制元数据在 create 时复制，context 成功后接管。
 * out_provider 必填，入口置 NULL；失败保留调用方所有权，不调用设备 IO。
 * 所有 size/version 精确匹配；Buffer/completion 遵循 Device Provider SPI。
 */
typedef struct {
  uint32_t size, version;
  hap_display_device_provider_config_t base;
  hap_display_output_features_t output_capabilities;
  hap_display_device_guarantees_t lifecycle_guarantees;
  hap_status_t (*prepare_transfer)(void *context);
  hap_status_t (*set_brightness)(void *context, uint32_t percent);
} hap_display_device_control_config_t;
#define HAP_DISPLAY_DEVICE_CONTROL_CONFIG_INITIALIZER \
  {sizeof(hap_display_device_control_config_t), HAP_DISPLAY_DEVICE_CONTROL_CONFIG_VERSION, \
   {sizeof(hap_display_device_provider_config_t), \
    HAP_DISPLAY_DEVICE_PROVIDER_CONFIG_VERSION, NULL, \
    {sizeof(hap_display_device_provider_ops_t), HAP_DISPLAY_DEVICE_PROVIDER_OPS_VERSION, \
     NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL}, NULL}, \
   HAP_DISPLAY_OUTPUT_POWER, 0, NULL, NULL}
hap_status_t hap_display_device_provider_create_with_control(
    const hap_display_device_control_config_t *config,
    hap_display_device_provider_t **out_provider);

/* 生命周期 Owner 使用，不供 Renderer 调用；未配置控制扩展时分别报告 POWER 和零保证。 */
hap_status_t hap_display_device_provider_get_output_capabilities(
    const hap_display_device_provider_t *provider,
    hap_display_output_features_t *out_features);
hap_status_t hap_display_device_provider_get_lifecycle_guarantees(
    const hap_display_device_provider_t *provider,
    hap_display_device_guarantees_t *out_guarantees);
/*
 * STARTED -> TRANSFER_READY；在 TRANSFER_READY 重复调用为无副作用成功。
 * 未实现保证返回 UNSUPPORTED，其他状态 INVALID_STATE；这些拒绝不改状态。
 * 回调失败进入 FAULTED，遵循上述 quiesce -> QUIESCED -> stop 的恢复路径。
 */
hap_status_t hap_display_device_provider_prepare_transfer(
    hap_display_device_provider_t *provider, uint32_t timeout_ms);
/* 不支持亮度返回 UNSUPPORTED；不隐式用黑色像素代替亮度/关屏控制。 */
hap_status_t hap_display_device_provider_set_brightness(
    hap_display_device_provider_t *provider, uint32_t percent, uint32_t timeout_ms);
#ifdef __cplusplus
}
#endif
#endif
