/*
 * Display Bootstrap —— Composition 层：Display 创建、素材注册与生命周期
 *
 * 定义素材帧、素材映射和 Display 配置结构。
 */
#ifndef HAP_BOOTSTRAP_OUTPUT_DISPLAY_H
#define HAP_BOOTSTRAP_OUTPUT_DISPLAY_H

#include <stddef.h>
#include <stdint.h>

#include <hap/error.h>
#include <hap/output/display/display.h>
#include <hap/output/grant.h>
#include <hap_bootstrap/output/display/display_runtime.h>
#include <hap_extension/output/display/display_device_provider.h>
#include <hap_extension/output/display/display_renderer.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_DISPLAY_ASSET_FRAME_VERSION UINT32_C(1)
#define HAP_DISPLAY_ASSET_MAPPING_VERSION UINT32_C(1)
#define HAP_DISPLAY_SLOT_MAPPING_VERSION UINT32_C(1)
#define HAP_DISPLAY_EXPRESSION_MAPPING_VERSION UINT32_C(1)
#define HAP_DISPLAY_RAW_ASSET_RENDERER_CONFIG_VERSION UINT32_C(1)
#define HAP_DISPLAY_CONFIG_VERSION UINT32_C(4)
#define HAP_DISPLAY_ID_MAX_BYTES UINT32_C(95)
#define HAP_DISPLAY_DEFAULT_TRANSFER_LINES UINT32_C(20)

/*
 * 一帧是 RGB565 像素，按行连续排列，无 stride。duration_ms 是到下一帧的
 * 显示时长；不循环序列的最后一帧必须为 0，表示保持。
 *
 * pixels 在 Renderer 生命周期内借用，通常由素材构建工具生成到固件只读区。
 * width * height * 2 必须恰好等于 pixel_bytes；尺寸必须与使用该素材的 Slot
 * 完全一致。Product 不应手工填写像素数组，PNG/JPEG/GIF 应通过 SDK 随附的
 * HapDisplayAssets.cmake 在正常构建过程中转换。
 */
typedef struct {
  uint32_t size;
  uint32_t version;
  uint32_t width;
  uint32_t height;
  hap_display_pixel_format_t pixel_format;
  const void *pixels;
  size_t pixel_bytes;
  uint32_t duration_ms;
} hap_display_asset_frame_t;

#define HAP_DISPLAY_ASSET_FRAME_INITIALIZER(width_, height_, pixels_, bytes_, \
                                            duration_ms_)                     \
  {(uint32_t)sizeof(hap_display_asset_frame_t),                               \
   HAP_DISPLAY_ASSET_FRAME_VERSION, (width_), (height_),                      \
   HAP_DISPLAY_PIXEL_FORMAT_RGB565, (pixels_), (bytes_), (duration_ms_)}

typedef struct {
  uint32_t size;
  uint32_t version;
  const char *asset_name; /* Product Scene 使用的逻辑名；create 时深拷贝 */
  const hap_display_asset_frame_t *frames; /* 至少一帧；像素内存保持借用 */
  uint32_t frame_count;
  uint32_t loop; /* 只能为 0 或 1；1 表示末帧后回到首帧 */
} hap_display_asset_mapping_t;

#define HAP_DISPLAY_ASSET_MAPPING_INITIALIZER(asset_name_, frames_, count_,   \
                                              loop_)                          \
  {(uint32_t)sizeof(hap_display_asset_mapping_t),                             \
   HAP_DISPLAY_ASSET_MAPPING_VERSION, (asset_name_), (frames_), (count_),     \
   (loop_)}

/*
 * Raw Renderer 把逻辑 slot_id 映射到物理像素矩形。rect 必须完全位于
 * Device Provider 报告的屏幕范围内。IMAGE/EXPRESSION 素材帧尺寸必须与 rect
 * 完全一致；TEXT 在该矩形内依据 Product Layer 的 alignment 和 text_scale 排版。
 * 多个 Layer 可以映射到不同 Slot；同一 Scene 不得重复使用同一个 slot_id。
 */
typedef struct {
  uint32_t size;
  uint32_t version;
  const char *slot_id;
  hap_display_rect_t rect;
} hap_display_slot_mapping_t;

#define HAP_DISPLAY_SLOT_MAPPING_INITIALIZER(slot_id_, x_, y_, width_,        \
                                             height_)                         \
  {(uint32_t)sizeof(hap_display_slot_mapping_t),                              \
   HAP_DISPLAY_SLOT_MAPPING_VERSION, (slot_id_),                              \
   {(uint32_t)sizeof(hap_display_rect_t), HAP_DISPLAY_RECT_VERSION, (x_),     \
    (y_), (width_), (height_)}}

/*
 * Raw Renderer 可把逻辑 expression_id 解析到已有 RGB565 素材序列。
 *
 * 这里不会复制或重新编码素材：expression_id 只是 Product 语义别名，asset_name
 * 必须先存在于同一个 config.asset_mappings 中。一个素材可被多个逻辑表情复用。
 * 不需要 EXPRESSION Layer 时，config 中的 expression_mappings/count 保持
 * NULL/0；此时 capabilities 不声明 EXPRESSION 支持。
 */
typedef struct {
  uint32_t size;
  uint32_t version;
  const char *expression_id;
  const char *asset_name;
} hap_display_expression_mapping_t;

#define HAP_DISPLAY_EXPRESSION_MAPPING_INITIALIZER(expression_id_,           \
                                                   asset_name_)               \
  {(uint32_t)sizeof(hap_display_expression_mapping_t),                        \
   HAP_DISPLAY_EXPRESSION_MAPPING_VERSION, (expression_id_), (asset_name_)}

/*
 * 创建成功后 Raw Renderer 接管 device_provider；创建失败时所有权仍归
 * Composition。mapping/slot/expression 元数据在 create 时深拷贝，像素数据保持
 * 借用直到 Renderer destroy。
 */
typedef struct {
  uint32_t size;
  uint32_t version;
  const char *renderer_id; /* 非空稳定 ID；用于注册和诊断 */
  hap_display_device_provider_t *device_provider; /* 创建成功后所有权转移 */
  const hap_display_asset_mapping_t *asset_mappings; /* 元数据深拷贝 */
  uint32_t asset_mapping_count;
  const hap_display_slot_mapping_t *slot_mappings; /* 元数据深拷贝 */
  uint32_t slot_mapping_count;
  const hap_display_expression_mapping_t *expression_mappings; /* 可选 */
  uint32_t expression_mapping_count;
  /*
   * Renderer 每次申请和提交的最大条带行数。值越大，DMA Buffer 和峰值内存越大，
   * 完整 Frame 所需提交次数越少。必须大于 0，并且不得超过 Panel 高度或 Provider
   * max_transfer_bytes 能力；通常使用默认的 20 行。
   */
  uint32_t transfer_lines;
} hap_display_raw_asset_renderer_config_t;

#define HAP_DISPLAY_RAW_ASSET_RENDERER_CONFIG_INITIALIZER(                    \
    renderer_id_, provider_, assets_, asset_count_, slots_, slot_count_)      \
  {(uint32_t)sizeof(hap_display_raw_asset_renderer_config_t),                 \
   HAP_DISPLAY_RAW_ASSET_RENDERER_CONFIG_VERSION, (renderer_id_),             \
   (provider_), (assets_), (asset_count_), (slots_), (slot_count_), NULL,     \
   UINT32_C(0), HAP_DISPLAY_DEFAULT_TRANSFER_LINES}

/*
 * 创建 Raw Asset Renderer。
 *
 * 该实现适合静态背景、图标、简单帧动画和 ASCII 文字，不依赖 LVGL 或 ESP
 * Emote。它始终支持 IMAGE + TEXT；只有配置 expression_mappings 时才支持
 * EXPRESSION。Renderer 创建成功后接管 device_provider，并在自身 destroy 时
 * 销毁 Provider；失败时 Provider 仍归 Composition，调用方负责销毁。
 *
 * 配置数组和字符串在 create 返回前深拷贝，但 frame.pixels 继续借用，因此生成
 * 的像素数据必须至少存活到 Renderer destroy。out_renderer 在任何失败返回时为
 * NULL。版本不匹配返回 HAP_ERROR_UNSUPPORTED；重复名称、无效尺寸或不一致的数组
 * 组合返回相应的参数/重复错误；内存不足返回 HAP_ERROR_NO_MEMORY。
 */
hap_status_t hap_bootstrap_display_raw_asset_renderer_create(
    const hap_display_raw_asset_renderer_config_t *config,
    hap_display_renderer_t **out_renderer);

/*
 * 创建成功后 Display 接管 renderer；创建失败时所有权仍归 Composition。
 */
typedef struct {
  uint32_t size;
  uint32_t version;
  const char *display_id; /* 非空稳定逻辑 ID；create 时复制 */
  hap_display_renderer_t *renderer; /* 创建成功后由 Display 接管 */
  uint32_t required_layer_kinds;
  uint32_t required_animation_properties;
  uint32_t required_output_features;
  uint32_t required_device_guarantees;
  uint32_t require_synchronous_present;
  uint32_t max_layers;
  uint32_t max_text_bytes; /* Both each TEXT and the complete Scene total. */
  uint32_t initial_brightness_percent;
  hap_output_grant_t *output_grant; /* Optional; borrowed until Display destroy. */
} hap_display_config_t;

#define HAP_DISPLAY_CONFIG_INITIALIZER(display_id_, renderer_)                \
  {(uint32_t)sizeof(hap_display_config_t), HAP_DISPLAY_CONFIG_VERSION,        \
   (display_id_), (renderer_), 0, 0, 0, 0, 0, HAP_DISPLAY_SCENE_MAX_LAYERS, \
   HAP_DISPLAY_SCENE_MAX_TEXT_BYTES, 100, NULL}

/*
 * 在指定共享 Runtime 上创建一个 Display。
 *
 * create 只建立对象关系，不启动任务或访问硬件。成功后 Display 接管 renderer；
 * 失败时 renderer 仍归 Composition。Runtime 必须比所有注册到它的 Display 活得
 * 更久，且只有全部 Display destroy 后才能 destroy Runtime。
 *
 * out_display 在失败时为 NULL。display_id 重复、结构或参数非法返回对应错误；
 * Runtime 状态不允许注册时返回 HAP_ERROR_INVALID_STATE。
 */
hap_status_t hap_bootstrap_display_create(
    hap_display_runtime_t *runtime, const hap_display_config_t *config,
    hap_display_t **out_display);

/*
 * Composition Owner 串行调用单个 Display 生命周期：
 * start -> activate -> quiesce -> stop -> destroy。
 *
 * start 会启动 Renderer/Provider 并读取设备能力，但此时不接受 Product Scene；
 * activate 后 hap_display_set_scene() 才合法。quiesce 关闭新提交并等待数据面形成
 * 屏障；只有随后 stop 成功才能 destroy。created/stopped 可以再次 start；
 * destroy 只允许在 created/stopped。任何生命周期函数都不能从 Renderer 或
 * Product Action 回调内重入调用。
 */
hap_status_t hap_bootstrap_display_start(hap_display_t *display);
hap_status_t hap_bootstrap_display_activate(hap_display_t *display);
hap_status_t hap_bootstrap_display_quiesce(hap_display_t *display);
hap_status_t hap_bootstrap_display_stop(hap_display_t *display);
hap_status_t hap_bootstrap_display_destroy(hap_display_t *display);

#ifdef __cplusplus
}
#endif

#endif
