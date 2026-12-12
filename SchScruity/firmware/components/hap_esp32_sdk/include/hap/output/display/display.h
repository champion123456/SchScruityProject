/*
 * Display —— Product API 层：屏幕画面提交
 *
 * Product 向屏幕提交画面的唯一接口。
 */
#ifndef HAP_OUTPUT_DISPLAY_H
#define HAP_OUTPUT_DISPLAY_H

#include <stdint.h>
#include <stddef.h>

#include <hap/error.h>
#include <hap/media/frame.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_DISPLAY_IMAGE_LAYER_VERSION UINT32_C(1)
#define HAP_DISPLAY_TEXT_LAYER_VERSION UINT32_C(1)
#define HAP_DISPLAY_EXPRESSION_LAYER_VERSION UINT32_C(1)
#define HAP_DISPLAY_BITMAP_LAYER_VERSION UINT32_C(1)
#define HAP_DISPLAY_PROGRESS_LAYER_VERSION UINT32_C(3)
#define HAP_DISPLAY_LAYOUT_VERSION UINT32_C(1)
#define HAP_DISPLAY_LAYER_VERSION UINT32_C(5)
#define HAP_DISPLAY_SCENE_VERSION UINT32_C(3)
#define HAP_DISPLAY_CAPABILITIES_VERSION UINT32_C(5)
#define HAP_DISPLAY_STATUS_VERSION UINT32_C(2)

#define HAP_DISPLAY_SCENE_MAX_LAYERS UINT32_C(16)
#define HAP_DISPLAY_TEXT_MAX_BYTES UINT32_C(4096)
#define HAP_DISPLAY_SCENE_MAX_TEXT_BYTES HAP_DISPLAY_TEXT_MAX_BYTES
#define HAP_DISPLAY_NAME_MAX_BYTES UINT32_C(95)

typedef struct hap_display hap_display_t;
typedef uint32_t hap_display_layer_kind_t;
typedef uint32_t hap_display_alignment_t;
typedef uint32_t hap_display_power_mode_t;
typedef uint32_t hap_display_text_encoding_t;

#define HAP_DISPLAY_TEXT_ENCODING_ASCII UINT32_C(1)
#define HAP_DISPLAY_TEXT_ENCODING_UTF8 UINT32_C(2)

#define HAP_DISPLAY_LAYER_IMAGE UINT32_C(1)
#define HAP_DISPLAY_LAYER_TEXT UINT32_C(2)
#define HAP_DISPLAY_LAYER_EXPRESSION UINT32_C(3)
#define HAP_DISPLAY_LAYER_BITMAP UINT32_C(4)
#define HAP_DISPLAY_LAYER_PROGRESS UINT32_C(5)
#define HAP_DISPLAY_LAYER_SHAPE UINT32_C(6)
#define HAP_DISPLAY_LAYER_CHART UINT32_C(7)

#define HAP_DISPLAY_CHART_LAYER_VERSION UINT32_C(1)
#define HAP_DISPLAY_CHART_MAX_VALUES UINT32_C(24)
#define HAP_DISPLAY_CHART_HEATMAP UINT32_C(1)
#define HAP_DISPLAY_CHART_LINE UINT32_C(2)
/* Inline, owned samples: 1..24 values in 0..maximum (1..65535).
 * Heatmap fills row-major, columns 1..count; gap 0..32 pixels.
 * Line needs >=2 values, equal X spacing; 0 is bottom, maximum is top.
 * thickness 1..16 pixels; radius 0..16 pixels. RGB888 colors.
 * All drawing is inset/clipped to the resolved layer bounds. Renderer rejects
 * bounds too small for cells/lines. One chart consumes one Scene layer. */
typedef struct {
  uint32_t size;
  uint32_t version;
  uint32_t mode;
  uint32_t count;
  uint32_t maximum;
  uint32_t columns;
  uint32_t gap;
  uint32_t radius;
  uint32_t thickness;
  uint32_t foreground_rgb;
  uint32_t background_rgb;
  uint16_t values[24];
} hap_display_chart_layer_t;
#define HAP_DISPLAY_CHART_LAYER_INITIALIZER \
  {(uint32_t)sizeof(hap_display_chart_layer_t), HAP_DISPLAY_CHART_LAYER_VERSION, \
   HAP_DISPLAY_CHART_HEATMAP, 0U, 100U, 12U, 4U, 3U, 2U, 0x18B7B6U, 0x142236U, {0}}

/* Real Composition-supplied fonts, not pixel scaling. */
#define HAP_DISPLAY_FONT_SLOT UINT32_C(0)
#define HAP_DISPLAY_FONT_CAPTION UINT32_C(1)
#define HAP_DISPLAY_FONT_BODY UINT32_C(2)
#define HAP_DISPLAY_FONT_TITLE UINT32_C(3)
#define HAP_DISPLAY_FONT_NUMERIC UINT32_C(4)

/* enabled=0 preserves legacy styling. RGB888 colors, pixel dimensions 0..1024,
 * opacity 0..255. Padding insets text without changing the layer bounds.
 * font_role=0 uses the Slot font/text_scale; other roles ignore text_scale
 * and require a mapped real font. Decoration does not create input targets. */
typedef struct {
  uint32_t enabled;
  uint32_t radius;
  uint32_t border_width;
  uint32_t border_rgb;
  uint32_t padding;
  uint32_t opacity;
  uint32_t font_role;
} hap_display_style_t;
#define HAP_DISPLAY_STYLE_INITIALIZER \
  {UINT32_C(0), UINT32_C(0), UINT32_C(0), UINT32_C(0), UINT32_C(0), \
   UINT32_C(255), HAP_DISPLAY_FONT_SLOT}

/* Asset-free primitives; custom artwork continues to use IMAGE assets. */
#define HAP_DISPLAY_SHAPE_PANEL UINT32_C(1)
#define HAP_DISPLAY_SHAPE_DOT UINT32_C(2)
#define HAP_DISPLAY_SHAPE_CAMERA UINT32_C(3)
#define HAP_DISPLAY_SHAPE_RECORDS UINT32_C(4)
#define HAP_DISPLAY_SHAPE_CHECK UINT32_C(5)
#define HAP_DISPLAY_SHAPE_SETTINGS UINT32_C(6)
#define HAP_DISPLAY_SHAPE_LAYER_VERSION UINT32_C(1)
typedef struct {
  uint32_t size;
  uint32_t version;
  uint32_t shape;
  uint32_t foreground_rgb;
  uint32_t background_rgb;
} hap_display_shape_layer_t;
#define HAP_DISPLAY_SHAPE_LAYER_INITIALIZER \
  {(uint32_t)sizeof(hap_display_shape_layer_t), HAP_DISPLAY_SHAPE_LAYER_VERSION, \
   HAP_DISPLAY_SHAPE_PANEL, UINT32_C(0xE8EDF5), UINT32_C(0x151D29)}
#define HAP_DISPLAY_LAYER_ARC UINT32_C(8)
#define HAP_DISPLAY_LAYER_BAR UINT32_C(9)

#define HAP_DISPLAY_LAYER_KIND_BIT(kind_)                                     \
  (UINT32_C(1) << ((uint32_t)(kind_) - UINT32_C(1)))

#define HAP_DISPLAY_ALIGN_START UINT32_C(1)
#define HAP_DISPLAY_ALIGN_CENTER UINT32_C(2)
#define HAP_DISPLAY_ALIGN_END UINT32_C(3)

#define HAP_DISPLAY_POWER_OFF UINT32_C(1)
#define HAP_DISPLAY_POWER_ON UINT32_C(2)
#define HAP_DISPLAY_POWER_KEEP UINT32_C(0)

/* Renderer-neutral placement relative to a Composition-defined Slot. */
typedef struct {
  uint32_t size;
  uint32_t version;
  hap_display_alignment_t horizontal_anchor;
  hap_display_alignment_t vertical_anchor;
  int32_t offset_x;
  int32_t offset_y;
  uint32_t width;
  uint32_t height;
} hap_display_layout_t;

#define HAP_DISPLAY_LAYOUT_INITIALIZER                                       \
  {(uint32_t)sizeof(hap_display_layout_t), HAP_DISPLAY_LAYOUT_VERSION,       \
   HAP_DISPLAY_ALIGN_CENTER, HAP_DISPLAY_ALIGN_CENTER, INT32_C(0),          \
   INT32_C(0), UINT32_C(0), UINT32_C(0)}

/*
 * IMAGE Layer 用于选择 Composition 已注册的图片或图片序列。
 *
 * asset_name 是稳定的逻辑资源名（例如 "watchface.dashboard"），不是文件路径、
 * 分区偏移或 C 符号名。Product 不需要知道素材来自静态 RGB565 Bundle、资源分区
 * 还是其他 Renderer 私有存储；实际允许值由当前 Renderer 的素材 Catalog 决定。
 * 未注册的名称由 Renderer 返回 HAP_ERROR_NOT_FOUND。
 *
 * asset_name_bytes 是字符串字节数，不包含末尾 '\0'。调用期间字符串只借给
 * Framework；hap_display_set_scene() 返回前会完成有界深拷贝。
 */
typedef struct {
  uint32_t size;
  uint32_t version;
  const char *asset_name;
  uint32_t asset_name_bytes;
} hap_display_image_layer_t;

#define HAP_DISPLAY_IMAGE_LAYER_INITIALIZER                                   \
  {(uint32_t)sizeof(hap_display_image_layer_t),                               \
   HAP_DISPLAY_IMAGE_LAYER_VERSION, NULL, UINT32_C(0)}

/*
 * TEXT Layer 用于把短文本写入 Composition 声明的逻辑 Slot。
 *
 * 颜色使用 0xRRGGBB。alignment 只作用于 slot_id 解析后的逻辑区域，不是屏幕
 * 坐标。background_enabled 只能为 0 或 1；0 表示只覆盖前景字形，1 表示同时
 * 使用 background_rgb 填充字形背景。text_scale 的有效范围是 1..8。
 *
 * Product 在提交 UTF-8 前应先通过 hap_display_get_capabilities() 检查
 * text_encoding；Raw Asset Renderer 只保证 ASCII，而 ESP Emote Renderer 可以
 * 由所选字体支持 UTF-8。text_bytes 是编码后的字节数，不是字符数量，也不包含
 * 末尾 '\0'。
 */
typedef struct {
  uint32_t size;
  uint32_t version;
  const char *text;
  uint32_t text_bytes;
  uint32_t foreground_rgb;
  uint32_t background_rgb;
  uint32_t background_enabled;
  hap_display_alignment_t horizontal_alignment;
  hap_display_alignment_t vertical_alignment;
  uint32_t text_scale;
} hap_display_text_layer_t;

#define HAP_DISPLAY_TEXT_LAYER_INITIALIZER                                    \
  {(uint32_t)sizeof(hap_display_text_layer_t),                                \
   HAP_DISPLAY_TEXT_LAYER_VERSION, NULL, UINT32_C(0), UINT32_C(0xFFFFFF),     \
   UINT32_C(0x000000), UINT32_C(0), HAP_DISPLAY_ALIGN_CENTER,                 \
   HAP_DISPLAY_ALIGN_CENTER, UINT32_C(2)}

/*
 * EXPRESSION Layer 用于选择 Composition 注册的表情。
 *
 * expression_id 是 Product Catalog 中的稳定逻辑表情名，例如 "happy"，不是
 * EAF 文件名、图片路径或厂商资源名。loop、fps、动画文件和透明策略均由
 * Renderer Catalog 决定。Composition 显式选择默认 Catalog 或声明自己的映射；
 * Product 只能提交本固件所选 Catalog 中存在的名称。
 *
 * expression_id_bytes 不包含末尾 '\0'。未知名称返回 HAP_ERROR_NOT_FOUND。
 */
typedef struct {
  uint32_t size;
  uint32_t version;
  const char *expression_id;
  uint32_t expression_id_bytes;
} hap_display_expression_layer_t;

#define HAP_DISPLAY_EXPRESSION_LAYER_INITIALIZER                              \
  {(uint32_t)sizeof(hap_display_expression_layer_t),                          \
   HAP_DISPLAY_EXPRESSION_LAYER_VERSION, NULL, UINT32_C(0)}

typedef struct {
  uint32_t property;
  int32_t from, to;
  uint32_t duration_ms;
  uint32_t repeat_count; /* 0 = repeat forever; a cycle includes reverse. */
  uint32_t alternate;
} hap_display_animation_t;

/*
 * BITMAP Layer presents one immutable dynamic RGB565 Frame. Unlike IMAGE,
 * this is not a Catalog asset. Framework and Renderer retain the Frame while
 * it can still be referenced by queued work, LVGL or an in-flight transfer.
 *
 * V1 intentionally performs no scaling or cropping: Frame dimensions must
 * equal the resolved Slot rectangle and stride must be width * 2 bytes.
 */
typedef struct {
  uint32_t size;
  uint32_t version;
  hap_media_frame_t *frame;
} hap_display_bitmap_layer_t;

#define HAP_DISPLAY_BITMAP_LAYER_INITIALIZER                                \
  {(uint32_t)sizeof(hap_display_bitmap_layer_t),                             \
   HAP_DISPLAY_BITMAP_LAYER_VERSION, NULL}

typedef struct {
  uint32_t size;
  uint32_t version;
  uint32_t value;
  uint32_t maximum;
  uint32_t show_label;
  uint32_t foreground_rgb;
  uint32_t background_rgb;
  /* arc=0: bar; arc=1: clockwise arc. 0 degrees=right, 90=down.
   * start_angle 0..359; sweep_angle 1..360; thickness 1..128 pixels.
   * LVGL arc maximum must not exceed INT16_MAX. */
  uint32_t arc;
  uint32_t start_angle;
  uint32_t sweep_angle;
  uint32_t thickness;
  /* segments=0: solid. Arc-only gradient: 2..72 segments, no more than
   * sweep_angle. Three RGB888 stops at 0%, 50%, 100% of the full scale.
   * Segment colors do not shift as the value changes. */
  uint32_t segments;
  uint32_t gradient_rgb[3];
} hap_display_progress_layer_t;

#define HAP_DISPLAY_PROGRESS_LAYER_INITIALIZER                              \
  {(uint32_t)sizeof(hap_display_progress_layer_t),                           \
   HAP_DISPLAY_PROGRESS_LAYER_VERSION, UINT32_C(0), UINT32_C(100),          \
   UINT32_C(0), UINT32_C(0xFFFFFF), UINT32_C(0x303030), UINT32_C(0), \
   UINT32_C(135), UINT32_C(270), UINT32_C(6), 0U, {0xFF4A3AU, 0xFFC43DU, 0x20D990U}}

/*
 * layer_id 是 Scene 间稳定的图层身份；slot_id 是逻辑位置。更新完整 Scene 时，
 * Renderer 必须保留 layer_id、kind 和内容均未变化的自驱动画播放状态。
 * layers 数组索引 0 是最下层，最后一个元素是最上层。
 */
typedef struct {
  uint32_t size;
  uint32_t version;
  const char *layer_id;
  uint32_t layer_id_bytes;
  const char *slot_id;
  uint32_t slot_id_bytes;
  hap_display_layer_kind_t kind;
  union {
    hap_display_image_layer_t image;
    hap_display_text_layer_t text;
    hap_display_expression_layer_t expression;
    hap_display_bitmap_layer_t bitmap;
    hap_display_progress_layer_t progress;
    hap_display_shape_layer_t shape;
    hap_display_chart_layer_t chart;
    struct {
      uint32_t color_rgb;
      uint32_t thickness;
      int32_t start_angle_tenths;
      uint32_t sweep_angle_tenths;
      uint32_t rounded;
    } arc;
    /* Passive bar whose orientation is determined by its resolved layout:
     * width >= height fills left to right; height > width fills bottom to top.
     * No input reader or widget callbacks: Product interprets Touch independently.
     * 0 <= minimum < maximum <= 32767; value is within that range.
     * At minimum the fill is empty, at maximum it covers the full track.
     * Colors are 0xRRGGBB; rounded is 0 or 1 (caps use half the shorter resolved side).
     * Layer size/layout is unchanged; negotiate the BAR kind before use. */
    struct {
      uint32_t minimum, maximum, value;
      uint32_t foreground_rgb, background_rgb;
      uint32_t rounded;
    } bar;
  } content;
  hap_display_layout_t layout;
  hap_display_style_t style;
  /* Effects are relative to the resolved layout rectangle inside the Slot.
   * Effective opacity is style.opacity * (animated or static opacity) / 255
   * when style.enabled is set; otherwise only layer opacity applies.
   * Unsupported effects are rejected. */
  uint32_t opacity;
  int32_t offset_x, offset_y;
  uint32_t animation_count;
  hap_display_animation_t animations[4];
} hap_display_layer_t;
#define HAP_DISPLAY_ANIMATION_OPACITY UINT32_C(1)
#define HAP_DISPLAY_ANIMATION_OFFSET_X UINT32_C(2)
#define HAP_DISPLAY_ANIMATION_OFFSET_Y UINT32_C(4)
#define HAP_DISPLAY_ANIMATION_ARC_START UINT32_C(8)
#define HAP_DISPLAY_ANIMATION_PROPERTIES_ALL UINT32_C(15)

#define HAP_DISPLAY_LAYER_INITIALIZER                                         \
  {(uint32_t)sizeof(hap_display_layer_t), HAP_DISPLAY_LAYER_VERSION, NULL,    \
   UINT32_C(0), NULL, UINT32_C(0), HAP_DISPLAY_LAYER_IMAGE,                   \
   {HAP_DISPLAY_IMAGE_LAYER_INITIALIZER}, HAP_DISPLAY_LAYOUT_INITIALIZER, \
   HAP_DISPLAY_STYLE_INITIALIZER, UINT32_C(255), 0, 0, 0, {{0}}}

/*
 * Product 每次提交完整 Scene，而不是增量修改单个 Layer。新 Scene 被接受后，
 * 未再次出现的旧 Layer 会消失。layer_count == 0 表示只以 clear_rgb 清屏。
 *
 * power_mode == OFF 与非空 layers 是合法组合：Framework 保存完整 Scene，
 * Renderer 停止向 Device Provider 提交像素并关闭显示。恢复时 Product 提交
 * power_mode == ON 的完整 Scene，或调用 set_output(ON) 呈现已保存的 Scene。
 *
 * layers[0] 是最下层，layers[layer_count - 1] 是最上层。layer_id 应在连续的
 * Scene 更新间保持稳定，这样自驱动画 Renderer 可以在内容没有变化时保留播放
 * 状态；slot_id 决定 Renderer 把内容放到哪个预配置区域。
 */
typedef struct {
  uint32_t size;
  uint32_t version;
  const hap_display_layer_t *layers;
  uint32_t layer_count;
  uint32_t clear_rgb;
  hap_display_power_mode_t power_mode;
  /* Immutable lease id when Composition configures an Output Grant. Expired
   * scenes are retained dark; only an explicitly submitted valid lease can
   * enable them. Zero is unrestricted only on a Display without a grant;
   * that Display rejects a nonzero id with INVALID_ARGUMENT before accepting
   * the Scene, including an OFF Scene. */
  uint64_t output_grant_id;
} hap_display_scene_t;

#define HAP_DISPLAY_SCENE_INITIALIZER                                         \
  {(uint32_t)sizeof(hap_display_scene_t), HAP_DISPLAY_SCENE_VERSION, NULL,    \
   UINT32_C(0), UINT32_C(0x000000), HAP_DISPLAY_POWER_ON, 0}

/*
 * Capabilities 在 Renderer 创建后即可查询，查询不启动任务或访问硬件；同一个
 * Renderer 生命周期内结果不可变。
 */
typedef struct {
  uint32_t size;
  uint32_t version;
  uint32_t supported_layer_kinds;
  uint32_t max_layers;
  uint32_t max_text_bytes;
  hap_display_text_encoding_t text_encoding;
  uint32_t ordered_layers;
  uint32_t transparent_text_background;
  uint32_t animated_expression;
  uint32_t layout_override;
  uint32_t styled_layers;
  uint32_t arc_progress;
  uint32_t gradient_progress;
  uint32_t animation_properties;
  uint32_t layer_effects; /* OPACITY/OFFSET_X/OFFSET_Y bits; static effects. */
  uint32_t synchronous_present; /* present + wait_idle confirms a full Scene. */
  uint32_t asynchronous_refresh; /* Renderer worker may refresh autonomously. */
  uint32_t output_features;
} hap_display_capabilities_t;

#define HAP_DISPLAY_CAPABILITIES_INITIALIZER                                  \
  {(uint32_t)sizeof(hap_display_capabilities_t),                              \
   HAP_DISPLAY_CAPABILITIES_VERSION, UINT32_C(0), UINT32_C(0),                \
   UINT32_C(0), HAP_DISPLAY_TEXT_ENCODING_ASCII, UINT32_C(0),                 \
   UINT32_C(0), UINT32_C(0), UINT32_C(0), UINT32_C(0), UINT32_C(0), UINT32_C(0), 0, 0, 0, 0, 0}

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_display_power_mode_t power_mode;
  uint32_t accepted_layer_count;
  uint64_t accepted_revision;
  hap_status_t last_status;
  uint32_t ready; /* Complete frame confirmed; an OFF-only saved Scene is not ready. */
  uint32_t brightness_percent;
  uint32_t output_known;
} hap_display_status_t;

#define HAP_DISPLAY_STATUS_INITIALIZER                                        \
  {(uint32_t)sizeof(hap_display_status_t), HAP_DISPLAY_STATUS_VERSION,        \
   HAP_DISPLAY_POWER_OFF, UINT32_C(0), UINT64_C(0), HAP_OK, 0, 100, 1}

typedef uint32_t hap_display_output_features_t;
#define HAP_DISPLAY_OUTPUT_POWER UINT32_C(1)
#define HAP_DISPLAY_OUTPUT_BRIGHTNESS UINT32_C(2)
#define HAP_DISPLAY_OUTPUT_FEATURES_ALL UINT32_C(3)
#define HAP_DISPLAY_OUTPUT_VERSION UINT32_C(1)
typedef struct {
  uint32_t size, version;
  hap_display_output_features_t fields;
  hap_display_power_mode_t power_mode;
  uint32_t brightness_percent;
} hap_display_output_t;
#define HAP_DISPLAY_OUTPUT_INITIALIZER \
  {sizeof(hap_display_output_t), HAP_DISPLAY_OUTPUT_VERSION, 0, HAP_DISPLAY_POWER_OFF, 100}

/* Scene KEEP preserves output. ON enables only after present completion; OFF
 * stops animation scheduling before changing the physical output. On rendering
 * failure ready is cleared and output closes; a new successful Scene recovers.
 * Hardware output-control failure requires quiesce -> stop -> start.
 * Brightness is the last accepted target, not a physical measurement. */
hap_status_t hap_display_set_output(hap_display_t *display,
    const hap_display_output_t *output, uint32_t timeout_ms);

/*
 * 提交一个完整 Scene。
 *
 * 典型 Product 用法（省略业务状态和错误处理）：
 *
 *   hap_display_layer_t layers[2];
 *   hap_display_scene_t scene = HAP_DISPLAY_SCENE_INITIALIZER;
 *
 *   layers[0] = (hap_display_layer_t)HAP_DISPLAY_LAYER_INITIALIZER;
 *   layers[0].layer_id = "face";
 *   layers[0].layer_id_bytes = 4;
 *   layers[0].slot_id = "expression";
 *   layers[0].slot_id_bytes = 10;
 *   layers[0].kind = HAP_DISPLAY_LAYER_EXPRESSION;
 *   layers[0].content.expression =
 *       (hap_display_expression_layer_t)
 *           HAP_DISPLAY_EXPRESSION_LAYER_INITIALIZER;
 *   layers[0].content.expression.expression_id = "happy";
 *   layers[0].content.expression.expression_id_bytes = 5;
 *
 *   layers[1] = (hap_display_layer_t)HAP_DISPLAY_LAYER_INITIALIZER;
 *   layers[1].layer_id = "clock";
 *   layers[1].layer_id_bytes = 5;
 *   layers[1].slot_id = "clock";
 *   layers[1].slot_id_bytes = 5;
 *   layers[1].kind = HAP_DISPLAY_LAYER_TEXT;
 *   layers[1].content.text =
 *       (hap_display_text_layer_t)HAP_DISPLAY_TEXT_LAYER_INITIALIZER;
 *   layers[1].content.text.text = "12:34";
 *   layers[1].content.text.text_bytes = 5;
 *
 *   scene.layers = layers;
 *   scene.layer_count = 2;
 *   status = hap_display_set_scene(display, &scene, 1000);
 *
 * 可从普通任务并发调用，但不可从 ISR 调用。timeout_ms 必须大于 0 且小于
 * UINT32_MAX，覆盖复制、排队及等待响应的总预算。TIMEOUT 不取消已入队命令；
 * Framework 保留在途 Scene 和 Buffer，调用方仍可立即释放自己的输入。
 * 同一 Display 的后续调用先等待前一命令结束，迟到响应不属于后续命令。
 * 可通过 get_status 查询最终接受状态；停止/销毁也必须先完成在途屏障。
 *
 * display 是 Bootstrap 创建并借给 Product 的 Display 实例。scene、layers 和
 * 所有字符串只在调用期间借用；Framework 在返回前完成有界深拷贝。
 *
 * HAP_OK 表示 Runtime 已接受 Scene。ON 会确认该 Revision 的完整首帧传输
 * 后开屏；OFF 仅保存 Scene 并关闭输出。它不确认 LCD 扫描或动画播放结束。
 *
 * 常见失败包括：结构版本或字段非法（HAP_ERROR_INVALID_ARGUMENT）、Display 尚未
 * activate 或正在停止（HAP_ERROR_INVALID_STATE）、当前 Renderer 不支持该 Layer
 * 组合（HAP_ERROR_UNSUPPORTED）、逻辑素材/表情名不存在
 *（HAP_ERROR_NOT_FOUND），以及队列或渲染在 timeout_ms 内未完成
 *（HAP_ERROR_TIMEOUT）。调用方应保留业务状态并决定重试、降级或上报。
 */
hap_status_t hap_display_set_scene(hap_display_t *display,
                                   const hap_display_scene_t *scene,
                                   uint32_t timeout_ms);

/* Waits until all physical transfers accepted before this call complete. */
hap_status_t hap_display_wait_idle(hap_display_t *display,
                                   uint32_t timeout_ms);

/*
 * 获取最近一次已接受 Scene 的线程安全快照。
 *
 * 调用方必须先使用 HAP_DISPLAY_STATUS_INITIALIZER。accepted_revision 可用于判断
 * 是否已有新 Scene 被 Runtime 接受；last_status 是最近一次渲染/调度状态，不是
 * LCD 可见像素确认。查询不会等待在途传输完成。
 */
hap_status_t hap_display_get_status(const hap_display_t *display,
                                    hap_display_status_t *out_status);

/*
 * 获取当前 Renderer 的线程安全、不可变能力快照。
 *
 * 调用方必须先使用 HAP_DISPLAY_CAPABILITIES_INITIALIZER。建议 Product 在首次
 * 提交前检查需要的 Layer kind、max_layers、文字编码和动画能力；同一个 Display
 * 生命周期内无需重复查询。能力存在不代表某个具体 asset_name/expression_id 已在
 * Product Catalog 注册。
 */
hap_status_t hap_display_get_capabilities(
    const hap_display_t *display,
    hap_display_capabilities_t *out_capabilities);

#ifdef __cplusplus
}
#endif

#endif
