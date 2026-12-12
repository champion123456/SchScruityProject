#ifndef HAP_ESP32_BOOTSTRAP_OUTPUT_DISPLAY_ESP_EMOTE_RENDERER_H
#define HAP_ESP32_BOOTSTRAP_OUTPUT_DISPLAY_ESP_EMOTE_RENDERER_H

#include <stddef.h>
#include <stdint.h>

#include <hap/error.h>
#include <hap/output/display/display.h>
#include <hap_extension/output/display/display_device_provider.h>
#include <hap_extension/output/display/display_renderer.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_ESP32_EMOTE_SLOT_MAPPING_VERSION UINT32_C(1)
#define HAP_ESP32_EMOTE_EXPRESSION_MAPPING_VERSION UINT32_C(1)
#define HAP_ESP32_EMOTE_STATIC_IMAGE_MAPPING_VERSION UINT32_C(1)
#define HAP_ESP32_EMOTE_RENDERER_CONFIG_VERSION UINT32_C(2)

/*
 * ESP Emote 的对象 Z-order 由 layout.json 固定。z_order 必须与对象在
 * layout.json 中从后到前的实际顺序一致；Renderer 只接受按该顺序提交的 Scene。
 *
 * 提交的 TEXT Layer 的水平对齐、垂直对齐和 text_scale 必须与对应 Slot 相同。
 * Slot 的 text_scale 默认与 HAP_DISPLAY_TEXT_LAYER_INITIALIZER 一致，
 * 仅用于上述匹配校验，不会缩放 assets 字体。
 * 真实字体、矩形和位置仍由 layout.json 决定。当前匹配的 ESP Emote 组件只会把
 * assets 中的 text_font 自动应用到内置 "toast_label"；映射到自定义 Label 的 TEXT Slot
 * 仍使用组件内置的 basic 字体，可能缺少中文字形。需要使用 assets
 * 字体的 Product 必须把 TEXT Slot 的 object_name 映射为 "toast_label"。
 * EXPRESSION Slot 的 object_name 必须是 "eye_anim"。
 * slot_id 是 Product Scene 使用的稳定逻辑名称，object_name 是 assets 分区内
 * layout.json 的厂商对象名；Product Behavior 只能看到前者。
 *
 * 同一 Scene 中每个 slot_id 最多出现一次，并且 Layer 数组顺序必须与 z_order
 * 递增顺序一致。建议为不会改变身份的表情、时间和状态文字使用稳定 layer_id，
 * 以便更新完整 Scene 时保留未变化动画的播放状态。
 */
typedef struct {
  uint32_t size;
  uint32_t version;
  const char *slot_id;    /* Product Scene 使用；create 时深拷贝 */
  const char *object_name; /* layout.json 对象名；create 时深拷贝 */
  hap_display_layer_kind_t kind; /* 仅 TEXT 或 EXPRESSION */
  uint32_t z_order; /* 所有映射 Slot 必须唯一并按实际前后顺序递增 */
  hap_display_alignment_t horizontal_alignment; /* TEXT 合同校验值 */
  hap_display_alignment_t vertical_alignment;   /* TEXT 合同校验值 */
  uint32_t text_scale; /* TEXT 合同校验值，范围 1..8 */
} hap_esp32_emote_slot_mapping_t;

#define HAP_ESP32_EMOTE_SLOT_MAPPING_INITIALIZER(                             \
    slot_id_, object_name_, kind_, z_order_)                                 \
  {(uint32_t)sizeof(hap_esp32_emote_slot_mapping_t),                          \
   HAP_ESP32_EMOTE_SLOT_MAPPING_VERSION, (slot_id_), (object_name_), (kind_), \
   (z_order_), HAP_DISPLAY_ALIGN_CENTER, HAP_DISPLAY_ALIGN_CENTER,            \
   UINT32_C(2)}

/*
 * expression_id 是 Product 使用的稳定逻辑名；emote_name 是 ESP Emote
 * emote.json 中的 emote 名称。EAF、loop 和 fps 只由所选资源包的 emote.json 定义，
 * Framework 不维护第二份播放参数。
 *
 * 一个 emote_name 可以映射多个 Product 语义，例如 laughing/funny 都复用
 * happy 动画；未知 expression_id 在提交 Scene 时返回 HAP_ERROR_NOT_FOUND。
 * slot_mappings 含 EXPRESSION Slot 时，expression_mappings 必须非 NULL，
 * expression_mapping_count 必须大于 0；不含时允许 NULL/0 的空映射。
 * 官方原版表情可使用 hap_esp32_bootstrap_esp_emote_default_renderer_create。
 */
typedef struct {
  uint32_t size;
  uint32_t version;
  const char *expression_id;
  const char *emote_name;
} hap_esp32_emote_expression_mapping_t;

#define HAP_ESP32_EMOTE_EXPRESSION_MAPPING_INITIALIZER(                      \
    expression_id_, emote_name_)                                              \
  {(uint32_t)sizeof(hap_esp32_emote_expression_mapping_t),                    \
   HAP_ESP32_EMOTE_EXPRESSION_MAPPING_VERSION, (expression_id_),              \
   (emote_name_)}

/*
 * object_name 是 layout.json 中 type 为 image 的对象；icon_name 是同一
 * assets 分区中 .bin 图标的基名。图标使用 RGB565A8，因此可以作为常驻背景而
 * 不遮挡动画或文字。Renderer 在加载布局后设置一次，Product 不参与逐帧合成。
 *
 * 该映射适合仪表盘、Logo 和固定状态图标。它不是 Product Scene 的 IMAGE Layer：
 * 图标在 Renderer activate/load layout 时绑定，之后每次
 * hap_display_set_scene() 只需提交 TEXT/EXPRESSION。需要运行时切换任意图片时应
 * 选择 Raw Asset Renderer，或为 ESP Emote 设计独立的受支持对象/配置。
 *
 * SDK 的 hap_generate_esp_emote_icon() CMake 函数可以在正常构建中把 PNG/JPEG
 * 转为 RGB565A8 .bin；其 SWAP_COLOR_BYTES 必须引用所选 Display Board Build
 * Profile，确保素材与本 Renderer 从 Device Provider 读取的 framebuffer 字节序一致。
 * Product 不应手工生成或提交像素数组，也不应手写字节序 0/1。
 */
typedef struct {
  uint32_t size;
  uint32_t version;
  const char *object_name;
  const char *icon_name;
} hap_esp32_emote_static_image_mapping_t;

#define HAP_ESP32_EMOTE_STATIC_IMAGE_MAPPING_INITIALIZER(                    \
    object_name_, icon_name_)                                                  \
  {(uint32_t)sizeof(hap_esp32_emote_static_image_mapping_t),                  \
   HAP_ESP32_EMOTE_STATIC_IMAGE_MAPPING_VERSION, (object_name_), (icon_name_)}

/* 单轮 EAF 的全部帧及末帧时长结束后通知；循环动画不通知。
 * 在厂商渲染任务中调用，禁止阻塞或重入 Display/Emote API，只宜投递事件。
 * 字符串仅在回调内借用，context 借用至 quiesce 成功；不是 LCD 实测确认。
 * layer_id 可用作播放代次，取消/替换的动画不会补发完成事件。
 */
typedef void (*hap_esp32_emote_animation_finished_fn)(
    const char *layer_id, const char *expression_id, void *context);

/*
 * 创建成功后 Renderer 接管 device_provider；失败时所有权仍归 Composition。
 * 配置和 Catalog 元数据在 create 时深拷贝。
 * Adapter 使用独立控制任务调用 Emote/GFX；共享 Display Runtime 只等待有界响应。
 * 控制命令超时后保留 Scene 副本、任务及厂商资源，quiesce/stop 在命令结束后重试。
 * 只有 stop 成功后才结束 Target 借用；不得强制删除仍在厂商调用中的任务。
 *
 * assets_partition_label 指向 ESP Emote 资源分区。width/height 必须与 Provider
 * 报告一致。clear_rgb 是 layout/config 固定背景色，Scene 使用其他 clear_rgb 时
 * 返回 HAP_ERROR_UNSUPPORTED。
 */
typedef struct {
  uint32_t size;
  uint32_t version;
  const char *renderer_id; /* 非空稳定 ID；create 时深拷贝 */
  hap_display_device_provider_t *device_provider; /* 成功后所有权转移 */
  const char *assets_partition_label; /* ESP Emote 资源分区，例如 "assets" */
  uint32_t width;  /* 必须与 Device Provider 报告的物理宽度一致 */
  uint32_t height; /* 必须与 Device Provider 报告的物理高度一致 */
  uint32_t clear_rgb; /* Product Scene 必须使用同一 0xRRGGBB 背景值 */
  uint32_t fps; /* Renderer 刷新上限；EAF 自身 fps 仍来自 emote.json */
  size_t buffer_pixels; /* 每个渲染 Buffer 的 RGB565 像素容量 */
  int32_t task_priority; /* ESP Emote Worker 的 FreeRTOS 优先级 */
  uint32_t task_stack_size_bytes;
  int32_t task_affinity; /* -1=不绑核；其他值必须是有效 Core */
  uint32_t task_stack_in_external_memory; /* 只能为 0/1 */
  uint32_t double_buffer; /* 只能为 0/1；1 使用双缓冲 */
  uint32_t buffer_dma; /* 只能为 0/1；必须与内存能力和 Provider 匹配 */
  uint32_t buffer_in_external_memory; /* 只能为 0/1；常用于 PSRAM 板 */
  const hap_esp32_emote_slot_mapping_t *slot_mappings; /* create 时深拷贝 */
  uint32_t slot_mapping_count;
  const hap_esp32_emote_expression_mapping_t *expression_mappings; /* 深拷贝 */
  uint32_t expression_mapping_count;
  const hap_esp32_emote_static_image_mapping_t *static_image_mappings; /* 可选 */
  uint32_t static_image_mapping_count;
  hap_esp32_emote_animation_finished_fn animation_finished; /* 可选 */
  void *animation_finished_context;
} hap_esp32_emote_renderer_config_t;

#define HAP_ESP32_EMOTE_RENDERER_CONFIG_INITIALIZER(                         \
    renderer_id_, provider_, partition_label_, width_, height_)              \
  {(uint32_t)sizeof(hap_esp32_emote_renderer_config_t),                       \
   HAP_ESP32_EMOTE_RENDERER_CONFIG_VERSION, (renderer_id_), (provider_),      \
   (partition_label_), (width_), (height_), UINT32_C(0x000000),               \
   UINT32_C(30), (size_t)(width_) * (size_t)UINT32_C(16), INT32_C(5),         \
   UINT32_C(6144), INT32_C(-1), UINT32_C(0), UINT32_C(1), UINT32_C(0),        \
   UINT32_C(1), NULL, UINT32_C(0), NULL, UINT32_C(0), NULL, UINT32_C(0), NULL, NULL}

/*
 * 创建 ESP Emote Renderer Adapter。
 *
 * SDK 中的 libhap.a 只包含 HAP Adapter；emote_init/emote_set_anim_emoji 等实现
 * 由 Product 选择的官方组件在最终链接时提供。使用本函数的 Product 必须声明与
 * SDK 匹配的依赖：
 *
 *   dependencies:
 *     espressif2022/esp_emote_expression:
 *       version: "==1.0.2"
 *     espressif2022/esp_emote_assets:
 *       version: "==0.1.2"
 *
 * Product 还必须提供 assets 分区。官方资源由 SDK 的
 * hap_generate_esp_emote_default_assets() 构建；其他资源可以使用官方
 * build_speaker_assets_bin()。SDK 不把素材嵌入 libhap.a，也不会自动划分分区。
 *
 * Renderer 只接受配置中已声明的 TEXT 和 EXPRESSION Slot；常驻背景/图标通过
 * static_image_mappings 绑定。Scene 的 clear_rgb、Layer 顺序、alignment、scale 和
 * expression_id 必须与配置/Catalog 一致，否则返回 NOT_FOUND 或 UNSUPPORTED。
 * GFX 不提供刷新区域取整入口；start 要求 Device 的 region_alignment_x/y 均为 1，
 * 否则返回 UNSUPPORTED，不能只扩展 flush 窗口而不重绘对应像素。
 *
 * create 只复制配置并建立 Adapter，不挂载分区或启动任务。成功后 Renderer 接管
 * device_provider，并在 destroy 时销毁它；失败时 Provider 仍归 Composition。
 * out_renderer 在失败时为 NULL。真实分区挂载、布局加载和 Buffer 分配发生在统一
 * start/activate 生命周期中，因此 create 成功不代表素材已存在或屏幕已有可见输出。
 */
hap_status_t hap_esp32_bootstrap_esp_emote_renderer_create(
    const hap_esp32_emote_renderer_config_t *config,
    hap_display_renderer_t **out_renderer);

/*
 * 显式选择 esp_emote_assets 0.1.2 原版布局和表情，复用上方工厂的完整生命周期。
 * 使用相同的 CONFIG_INITIALIZER；所有 mapping 指针必须为 NULL、count 为 0，
 * 否则返回 INVALID_ARGUMENT。函数不修改 config，不覆盖调用方已有映射。
 *
 * 默认 EXPRESSION Slot 为 "face"，映射到原版布局的 eye_anim，z_order 为 0。
 * 支持的 expression_id 与官方 emote.json 同名：happy、laughing、funny、loving、
 * embarrassed、confident、delicious、sad、crying、sleepy、silly、angry、surprised、
 * shocked、thinking、winking、relaxed、confused、neutral、idle。多个 ID 复用动画；
 * 文件、循环和帧率完全由官方资源定义。未列出的 ID 返回 NOT_FOUND。
 *
 * width/height 必须是官方布局尺寸 320/240、360/360 或 1024/600，clear_rgb 必须为
 * 黑色 0，否则返回 UNSUPPORTED；这不表示任意 Provider 都能达到动画帧率。
 * 其余配置原样传给通用工厂。需要其他布局、文字或映射时使用上方通用工厂。
 * Composition 必须把对应尺寸的官方资源构建并烧入 assets_partition_label。
 *
 * config/out_renderer 不得为 NULL。配置 size 错误返回 INVALID_ARGUMENT，version
 * 不支持返回 UNSUPPORTED；其他错误原样透传通用工厂。失败时有效 out_renderer
 * 被置 NULL，Provider 所有权不转移；成功后所有权与配置深拷贝规则同上方工厂。
 * create 不访问硬件或启动播放，资源存在性在 activate 时验证。
 */
hap_status_t hap_esp32_bootstrap_esp_emote_default_renderer_create(
    const hap_esp32_emote_renderer_config_t *config,
    hap_display_renderer_t **out_renderer);

#ifdef __cplusplus
}
#endif

#endif
