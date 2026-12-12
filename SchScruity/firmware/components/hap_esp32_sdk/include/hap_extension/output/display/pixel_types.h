/* Display Pixel Types — Extension 层：像素格式、区域与传输完成类型。 */
#ifndef HAP_EXTENSION_OUTPUT_DISPLAY_PIXEL_TYPES_H
#define HAP_EXTENSION_OUTPUT_DISPLAY_PIXEL_TYPES_H
#include <stddef.h>
#include <stdint.h>
#include <hap/error.h>
#ifdef __cplusplus
extern "C" {
#endif
#define HAP_DISPLAY_DEVICE_INFO_VERSION UINT32_C(3)
#define HAP_DISPLAY_RECT_VERSION UINT32_C(1)

typedef uint32_t hap_display_pixel_format_t;

#define HAP_DISPLAY_PIXEL_FORMAT_RGB565 UINT32_C(1)

typedef struct {
  uint32_t size;
  uint32_t version;
  uint32_t width;
  uint32_t height;
  hap_display_pixel_format_t pixel_format;
  uint32_t swap_color_bytes;
  /* Maximum bytes in one submitted RGB565 region. Must fit a full-width
   * strip of region_alignment_y rows;
   * dimensions and this limit remain fixed between start and stop. */
  size_t max_transfer_bytes;
  /* Pixel granularity of submitted regions: x/width must be multiples of X,
   * y/height multiples of Y. Both are positive; 1 means unrestricted. Display
   * width/height must also be multiples of X/Y. Renderers expand dirty areas
   * before rasterizing, including strip boundaries; changing only the submitted
   * rectangle without rendering the added pixels is invalid. Fixed until stop. */
  uint32_t region_alignment_x;
  uint32_t region_alignment_y;
} hap_display_device_info_t;

#define HAP_DISPLAY_DEVICE_INFO_INITIALIZER                                    \
  {(uint32_t)sizeof(hap_display_device_info_t),                                \
   HAP_DISPLAY_DEVICE_INFO_VERSION,                                            \
   UINT32_C(0),                                                                \
   UINT32_C(0),                                                                \
   HAP_DISPLAY_PIXEL_FORMAT_RGB565,                                            \
   UINT32_C(0), 0, UINT32_C(1), UINT32_C(1)}

typedef struct {
  uint32_t size;
  uint32_t version;
  uint32_t x;
  uint32_t y;
  uint32_t width;
  uint32_t height;
} hap_display_rect_t;

#define HAP_DISPLAY_RECT_INITIALIZER                                           \
  {(uint32_t)sizeof(hap_display_rect_t),                                       \
   HAP_DISPLAY_RECT_VERSION,                                                   \
   UINT32_C(0),                                                                \
   UINT32_C(0),                                                                \
   UINT32_C(0),                                                                \
   UINT32_C(0)}

/*
 * 成功接受的 submit_region 必须且只能 completion 一次，拒绝提交不得回调。
 * pixels/context 借用至 completion 返回；传输失败或 wait_idle 超时不提前结束借用。
 * completion 可在提交期间同步调用，也可从任务或硬件 ISR 调用，必须识别调用上下文，
 * 不得阻塞或重入 Provider/Target；非零返回值仅表示请求 ISR 退出时切换任务。
 */
typedef uint32_t (*hap_display_submit_completion_fn)(void *completion_context,
                                                     hap_status_t status);

#ifdef __cplusplus
}
#endif
#endif
