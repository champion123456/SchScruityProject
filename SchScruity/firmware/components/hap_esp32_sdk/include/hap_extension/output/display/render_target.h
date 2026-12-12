/* Display Render Target — Extension 层：Renderer 借用的受限像素输出端口。 */
#ifndef HAP_EXTENSION_OUTPUT_DISPLAY_RENDER_TARGET_H
#define HAP_EXTENSION_OUTPUT_DISPLAY_RENDER_TARGET_H
#include <hap_extension/output/display/pixel_types.h>
#ifdef __cplusplus
extern "C" {
#endif

typedef struct hap_display_render_target hap_display_render_target_t;

/*
 * Target 由 Display 创建、持有并绑定到唯一 Renderer；不提供公开构造、销毁、
 * Device 取回或电源/生命周期函数。Renderer 从 start 借用至 stop 成功。
 * start 失败不结束借用；START_FAILED 中仍可通过 release_buffer 完成 stop。
 * 它是独立 opaque 类型，不能当作 Device Provider Handle 使用。
 * 所有操作由 Renderer 在规定的串行上下文调用，不可从 ISR 调用。
 * get_info 可在 start 内及其成功后使用，out 使用 HAP_DISPLAY_DEVICE_INFO_INITIALIZER。
 */
hap_status_t hap_display_render_target_get_info(
    const hap_display_render_target_t *target, hap_display_device_info_t *out);

/*
 * acquire 在 Renderer start 中执行；bytes>0，out_buffer 必填并在入口置 NULL。
 * 只交付满足 Device DMA 约束的内存，分配失败返回 NO_MEMORY。
 * release 用于 start 失败回滚或 stop；Buffer 必须属于本 Target，且无在途借用。
 * 只有 HAP_OK 才结束该 Buffer 的借用；失败保持指针有效及借用关系不变，
 * 可在 stop 中用同一指针重试。成功后 Renderer 清除对应指针，不得再次归还。
 * Target 及底层 Device 必须遵循相同的释放后置条件，不能已释放却返回失败。
 * Buffer 在 stop 返回成功前全部归还；不能在 completion 内释放或复用它。
 */
hap_status_t hap_display_render_target_acquire_buffer(
    hap_display_render_target_t *target, size_t bytes, void **out_buffer);
hap_status_t hap_display_render_target_release_buffer(
    hap_display_render_target_t *target, void *buffer);

/*
 * 只在框架授权的活动阶段提交，包括 Renderer 自有 Worker。框架在提交前完成
 * Device prepare_transfer；这里不调用 activate/set_power，暗态首帧同样可传输。
 * rect 必须在目标尺寸内；pixels 可来自 Target Buffer 或满足 Device 传输约束的
 * Renderer 自有 Buffer，后者由 Renderer 保证借用结束前不释放或复用。
 * pixel_bytes=width*height*2；RGB565 按 get_info 的字节序要求准备。
 * 同时最多一个在途 Region，重复提交返回 WOULD_BLOCK。
 * 成功恰有一次 completion，可同步或从 ISR 到达；失败不触发 completion。
 * pixels 借用至 completion 返回，回调只发完成通知，不操作 LVGL 或 Product。
 * 不返回 Device Handle，不接受私有命令或寄存器访问。
 */
hap_status_t hap_display_render_target_submit_region(
    hap_display_render_target_t *target, const hap_display_rect_t *rect,
    hap_display_pixel_format_t format, const void *pixels, size_t pixel_bytes,
    hap_display_submit_completion_fn completion, void *completion_context);

/*
 * 等待已提交 Region 及 completion 返回，timeout_ms=1..UINT32_MAX-1。
 * TIMEOUT 不取消借用、不允许释放 Buffer；Renderer 必须继续收尾至屏障成立。
 * Quiesce 关闭新提交；在途 Buffer 和 completion 必须保留至屏障成立。
 */
hap_status_t hap_display_render_target_wait_idle(
    hap_display_render_target_t *target, uint32_t timeout_ms);
#ifdef __cplusplus
}
#endif
#endif
