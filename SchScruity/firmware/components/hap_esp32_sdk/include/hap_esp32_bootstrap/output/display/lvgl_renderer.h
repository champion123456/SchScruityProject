/*
 * ESP32 LVGL Renderer -- platform Composition factory.
 *
 * Product Behavior must continue to use hap/output/display/display.h.  This
 * Header belongs only to the ESP32 Composition boundary that selects LVGL.
 */
#ifndef HAP_ESP32_BOOTSTRAP_OUTPUT_DISPLAY_LVGL_RENDERER_H
#define HAP_ESP32_BOOTSTRAP_OUTPUT_DISPLAY_LVGL_RENDERER_H

#include <stddef.h>
#include <stdint.h>

#include <lvgl.h>
#include <hap_esp32_bootstrap/output/display/lvgl_font.h>

#include <hap/error.h>
#include <hap/input/pager.h>
#include <hap/output/display/display.h>
#include <hap_bootstrap/output/display/display.h>
#include <hap_extension/output/display/display_device_provider.h>
#include <hap_extension/output/display/display_renderer.h>
#include <hap_esp32_bootstrap/output/display/esp_emote_renderer.h>

/*
 * The runnable Renderer is compiled into libhap.a while LVGL is compiled by
 * the Product.  Reject a Product configuration whose public LVGL ABI differs
 * from the one used to build the archive; those mismatches otherwise link
 * successfully and corrupt the Adapter-owned driver and animation objects.
 */
#if LVGL_VERSION_MAJOR != 8 || LVGL_VERSION_MINOR != 4 ||                    \
    LVGL_VERSION_PATCH != 0 || LV_COLOR_DEPTH != 16 ||                       \
    LV_COLOR_16_SWAP != 0 || LV_USE_USER_DATA != 1 ||                        \
    LV_USE_LARGE_COORD != 0 || LV_BIG_ENDIAN_SYSTEM != 0 ||                  \
    LV_USE_FONT_COMPRESSED != 1 || LV_FONT_FMT_TXT_LARGE != 1
#error "HAP ESP32 LVGL Renderer requires the supported LVGL 8.4.0 ABI configuration"
#endif

#if defined(__cplusplus)
static_assert(sizeof(void *) == 4U,
              "HAP ESP32 LVGL Renderer requires a 32-bit target ABI");
static_assert(sizeof(lv_color_t) == 2U,
              "HAP ESP32 LVGL Renderer requires RGB565 lv_color_t");
static_assert(sizeof(lv_disp_draw_buf_t) == 28U,
              "LVGL draw-buffer ABI differs from libhap.a");
static_assert(offsetof(lv_disp_draw_buf_t, flushing) == 16U,
              "LVGL draw-buffer field layout differs from libhap.a");
static_assert(sizeof(lv_disp_drv_t) == 80U,
              "LVGL display-driver ABI differs from libhap.a");
static_assert(offsetof(lv_disp_drv_t, user_data) == 76U,
              "LVGL display-driver field layout differs from libhap.a");
static_assert(sizeof(lv_anim_t) == 68U,
              "LVGL animation ABI differs from libhap.a");
static_assert(offsetof(lv_anim_t, user_data) == 24U,
              "LVGL animation field layout differs from libhap.a");
static_assert(sizeof(lv_img_dsc_t) == 12U,
              "LVGL image-descriptor ABI differs from libhap.a");
static_assert(offsetof(lv_img_dsc_t, data) == 8U,
              "LVGL image-descriptor field layout differs from libhap.a");
#else
_Static_assert(sizeof(void *) == 4U,
               "HAP ESP32 LVGL Renderer requires a 32-bit target ABI");
_Static_assert(sizeof(lv_color_t) == 2U,
               "HAP ESP32 LVGL Renderer requires RGB565 lv_color_t");
_Static_assert(sizeof(lv_disp_draw_buf_t) == 28U,
               "LVGL draw-buffer ABI differs from libhap.a");
_Static_assert(offsetof(lv_disp_draw_buf_t, flushing) == 16U,
               "LVGL draw-buffer field layout differs from libhap.a");
_Static_assert(sizeof(lv_disp_drv_t) == 80U,
               "LVGL display-driver ABI differs from libhap.a");
_Static_assert(offsetof(lv_disp_drv_t, user_data) == 76U,
               "LVGL display-driver field layout differs from libhap.a");
_Static_assert(sizeof(lv_anim_t) == 68U,
               "LVGL animation ABI differs from libhap.a");
_Static_assert(offsetof(lv_anim_t, user_data) == 24U,
               "LVGL animation field layout differs from libhap.a");
_Static_assert(sizeof(lv_img_dsc_t) == 12U,
               "LVGL image-descriptor ABI differs from libhap.a");
_Static_assert(offsetof(lv_img_dsc_t, data) == 8U,
               "LVGL image-descriptor field layout differs from libhap.a");
#endif

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_ESP32_LVGL_SLOT_MAPPING_VERSION UINT32_C(1)
#define HAP_ESP32_LVGL_PROCEDURAL_EXPRESSION_MAPPING_VERSION UINT32_C(1)
#define HAP_ESP32_LVGL_RENDERER_CONFIG_VERSION UINT32_C(7)

/* Create-time resource bounds owned by this Adapter. */
#define HAP_ESP32_LVGL_RENDERER_MAX_SLOT_MAPPINGS UINT32_C(64)
#define HAP_ESP32_LVGL_RENDERER_MAX_ASSET_MAPPINGS UINT32_C(64)
#define HAP_ESP32_LVGL_RENDERER_MAX_EXPRESSION_MAPPINGS UINT32_C(64)
#define HAP_ESP32_LVGL_RENDERER_MAX_PROCEDURAL_EXPRESSION_MAPPINGS UINT32_C(64)
#define HAP_ESP32_LVGL_RENDERER_MAX_OBJECT_COUNT                         \
  HAP_DISPLAY_SCENE_MAX_LAYERS

/* Supported values for hap_esp32_lvgl_slot_mapping_t.text_wrap. */
typedef uint32_t hap_esp32_lvgl_text_wrap_t;
#define HAP_ESP32_LVGL_TEXT_WRAP_NONE UINT32_C(1)
#define HAP_ESP32_LVGL_TEXT_WRAP_WORD UINT32_C(2)

/* Supported values for hap_esp32_lvgl_slot_mapping_t.text_overflow. */
typedef uint32_t hap_esp32_lvgl_text_overflow_t;
#define HAP_ESP32_LVGL_TEXT_OVERFLOW_CLIP UINT32_C(1)
#define HAP_ESP32_LVGL_TEXT_OVERFLOW_ELLIPSIS UINT32_C(2)
#define HAP_ESP32_LVGL_TEXT_OVERFLOW_SCROLL_VERTICAL UINT32_C(3)

typedef uint32_t hap_esp32_lvgl_face_pose_t;
#define HAP_ESP32_LVGL_FACE_POSE_NEUTRAL UINT32_C(1)
#define HAP_ESP32_LVGL_FACE_POSE_HAPPY UINT32_C(2)
#define HAP_ESP32_LVGL_FACE_POSE_BLINK UINT32_C(3)
#define HAP_ESP32_LVGL_FACE_POSE_WORKING UINT32_C(4)
#define HAP_ESP32_LVGL_FACE_POSE_COMPLETE UINT32_C(5)
#define HAP_ESP32_LVGL_FACE_POSE_FAILURE UINT32_C(6)

/* Maps a semantic expression_id to an asset-free LVGL face. */
typedef struct {
  uint32_t size;
  uint32_t version;
  const char *expression_id;
  hap_esp32_lvgl_face_pose_t pose;
  uint32_t foreground_rgb;
  uint32_t blink_period_ms;
} hap_esp32_lvgl_procedural_expression_mapping_t;

#define HAP_ESP32_LVGL_PROCEDURAL_EXPRESSION_MAPPING_INITIALIZER(           \
    expression_id_, pose_)                                                   \
  {(uint32_t)sizeof(hap_esp32_lvgl_procedural_expression_mapping_t),        \
   HAP_ESP32_LVGL_PROCEDURAL_EXPRESSION_MAPPING_VERSION, (expression_id_),  \
   (pose_), UINT32_C(0xFFFFFF), UINT32_C(0)}

/*
 * Maps one stable Product slot_id to a physical screen rectangle and the
 * Layer kinds accepted by that rectangle.
 *
 * allowed_layer_kinds is a non-zero bit mask composed from
 * HAP_DISPLAY_LAYER_KIND_BIT(). A Scene may use a configured Slot at most
 * once. Rectangle overlap is allowed and Scene array order remains Z-order.
 * BAR uses the resolved Layer geometry for orientation: width >= height is horizontal,
 * height > width is vertical, following the Product BAR fill-direction contract.
 * BAR is passive and does not create an LVGL input device; use HAP Raw Touch
 * for Product interaction.
 *
 * A Slot that accepts TEXT must provide text_scale (1..8). NULL text_font
 * selects config.fallback_font unless the Scene specifies a font role.
 * text_font and its acyclic LVGL 8.4 fallback chain are borrowed until Renderer
 * destroy and must remain unchanged/alive during that time. The Renderer
 * preserves the original callback font identity and does not modify font data.
 * Resolution order is the product font, its existing fallback chain, then the
 * configured fallback_font, then a visible '?' glyph. Unresolved glyphs do
 * not fail the Scene or rewrite its text, regardless of LV_USE_FONT_PLACEHOLDER.
 * Each Slot/role font handle logs only its first unresolved codepoint.
 * Line metrics include the fallback chain's ascent/descent; fallback may grow
 * line height. Slot clipping/wrapping still applies.
 * Invalid UTF-8 returns HAP_ERROR_INVALID_ARGUMENT before Scene commit.
 *
 * text_wrap and text_overflow are required for a TEXT Slot. Vertical scrolling
 * uses scroll_speed_pixels_per_second and the start/end pause values; those
 * three values must be greater than zero only for SCROLL_VERTICAL and must be
 * zero for CLIP or ELLIPSIS. Non-TEXT Slots must use a NULL font, text_scale 0,
 * wrap/overflow 0 and zero scrolling values.
 *
 * Create deep-copies slot_id and this metadata. It only borrows text_font.
 */
typedef struct {
  uint32_t size;
  uint32_t version;
  const char *slot_id;
  hap_display_rect_t rect;
  uint32_t allowed_layer_kinds;
  const lv_font_t *text_font;
  uint32_t text_scale;
  hap_esp32_lvgl_text_wrap_t text_wrap;
  hap_esp32_lvgl_text_overflow_t text_overflow;
  uint32_t scroll_speed_pixels_per_second;
  uint32_t scroll_start_pause_ms;
  uint32_t scroll_end_pause_ms;
} hap_esp32_lvgl_slot_mapping_t;

#define HAP_ESP32_LVGL_SLOT_MAPPING_INITIALIZER(                              \
    slot_id_, x_, y_, width_, height_, allowed_layer_kinds_)                 \
  {(uint32_t)sizeof(hap_esp32_lvgl_slot_mapping_t),                           \
   HAP_ESP32_LVGL_SLOT_MAPPING_VERSION,                                       \
   (slot_id_),                                                               \
   {(uint32_t)sizeof(hap_display_rect_t), HAP_DISPLAY_RECT_VERSION, (x_),     \
    (y_), (width_), (height_)},                                               \
   (allowed_layer_kinds_),                                                    \
   NULL,                                                                      \
   UINT32_C(0),                                                               \
   UINT32_C(0),                                                               \
   UINT32_C(0),                                                               \
   UINT32_C(0),                                                               \
   UINT32_C(0),                                                               \
   UINT32_C(0)}

/*
 * Complete resource and mapping contract for one HAP LVGL Renderer.
 *
 * Ownership and copied/borrowed data:
 * - create success transfers device_provider ownership to the Renderer;
 * - create failure leaves device_provider owned by Composition;
 * - renderer_id, all mapping arrays and their strings are deep-copied;
 * - RGB565 frame pixels inside asset_mappings and LVGL fonts inside
 *   slot_mappings remain borrowed until Renderer destroy.
 *
 * slot_mapping_count must be 1..MAX_SLOT_MAPPINGS. Asset/expression arrays use
 * NULL/0 together and cannot exceed their public maxima. An expression id may
 * map either to an asset in the same config or to one procedural face; the two
 * namespaces may not contain the same id. Slot, asset and expression logical
 * names must be unique within their own namespaces.
 *
 * max_object_count is 1..HAP_ESP32_LVGL_RENDERER_MAX_OBJECT_COUNT and is the
 * maximum number of simultaneously visible Scene Layers. It need not equal the
 * number of configured Slots because a Product may configure more layouts than
 * a single Scene can display.
 *
 * draw_buffer_lines and command_queue_capacity must be greater than zero.
 * draw_buffer_count is 1 or 2. The Renderer allocates RGB565 Draw Buffers at
 * start after reading the physical width from the Device Provider; the buffers
 * use external memory only when draw_buffer_in_external_memory is 1. The flag
 * is a strict requirement rather than a fallback preference.
 * Unrotated Draw Buffers share CPU-accessible Target buffers when their memory
 * type matches this flag; otherwise separate Draw Buffers are allocated.
 * A shared buffer is reused only after the completion-return barrier.
 * rotation_degrees is 0 or 180 and is applied by LVGL before partial regions
 * are submitted.
 * Dirty areas are expanded before rendering to the Device Info region alignment.
 * draw_buffer_lines must fit at least region_alignment_y rows; LVGL rounds strip
 * heights down to that granularity without exceeding the configured buffer.
 *
 * task_stack_size_bytes, tick_period_ms and flush_timeout_ms must be greater
 * than zero. task_affinity is -1 for no affinity or a valid target core.
 * Boolean fields accept only 0 or 1. No Task, LVGL object, Draw Buffer or
 * hardware resource is created before Renderer start.
 */
typedef struct {
  uint32_t size;
  uint32_t version;
  const char *renderer_id;
  hap_display_device_provider_t *device_provider;

  const hap_esp32_lvgl_slot_mapping_t *slot_mappings;
  uint32_t slot_mapping_count;
  const hap_display_asset_mapping_t *asset_mappings;
  uint32_t asset_mapping_count;
  const hap_display_expression_mapping_t *expression_mappings;
  uint32_t expression_mapping_count;
  const hap_esp32_lvgl_procedural_expression_mapping_t
      *procedural_expression_mappings;
  uint32_t procedural_expression_mapping_count;

  uint32_t max_object_count;
  uint32_t draw_buffer_lines;
  uint32_t draw_buffer_count;
  uint32_t draw_buffer_in_external_memory;
  uint32_t command_queue_capacity;
  uint32_t rotation_degrees;

  int32_t task_priority;
  uint32_t task_stack_size_bytes;
  int32_t task_affinity;
  uint32_t task_stack_in_external_memory;
  uint32_t tick_period_ms;
  uint32_t flush_timeout_ms;
  /* Borrowed until destroy: caption/body/title/numeric (role minus one).
   * NULL selects fallback_font. Explicit product fonts and their existing
   * chains precede fallback_font. Borrowing, callback identity, line metrics
   * and final '?' resolution follow text_font above. */
  const lv_font_t *role_fonts[4];
  /* Optional official Emote asset partition and semantic name mappings.
   * Use NULL/NULL/0 together to disable. Names/metadata are copied at create;
   * the partition is mounted at start and released at stop. The same logical
   * expression id cannot also occur in RGB565/procedural mappings.
   * emote.json is the only source of file/fps/loop; fps must be 1..60.
   * Assets use official esp_emote_assets 0.1.2 packaging. The implementation
   * links esp_emote_gfx ==3.0.5 and esp_mmap_assets ==1.4.0; no GFX task or
   * second physical display is initialized. Source frames must be full-frame
   * 8-bit palette or 24-bit EAF, <=480x480, <=1023 playable frames followed by
   * the official terminal flag. Unsupported formats fail explicitly.
   * layout.json's anim object named eye_anim may set anim.mirror to "auto"
   * or "true" for a horizontal eye pair; absent/"false" keeps a single image.
   * Other layout objects/coordinates are not imported: LVGL slots own geometry.
   * The pair shares one decoder, with a source-width/8 central gap. Active
   * players require two RGB565 composed canvases plus one block in PSRAM. Images
   * fit the expression slot with preserved aspect ratio on a black background.
   * Hidden/replaced players release decoder buffers on the LVGL worker.
   * Only trusted, firmware-packaged assets are accepted; not a remote upload
   * decoder. Resource/decode failures are reported, not procedural fallbacks. */
  const char *emote_assets_partition_label;
  const hap_esp32_emote_expression_mapping_t *emote_expression_mappings;
  uint32_t emote_expression_mapping_count;
  /* Optional output port. Factory returns a borrowed native LVGL scroll/snap
   * controller, owned until Renderer destroy. Only usable while Display ACTIVE.
   * Renderer owns its indev and timer; it does not read hardware or take Touch
   * ownership. Product forwards its chosen gesture through hap/input/pager.h.
   * NULL creates no controller. Configure is bounded by LVGL coordinate limits. */
  hap_pager_t **out_pager;
  /* Required, borrowed until destroy: final font after each product chain.
   * Choose the built-in 14/16/24/40 px font matching the desired fallback size;
   * glyphs retain that font's size (there is no automatic size conversion).
   * Built-ins include ASCII, GB2312's 6763 Han characters and common Chinese
   * punctuation. The ordinary initializer selects 16 px for all unset fonts.
   * A custom replacement must provide '?' for final visible substitution;
   * its glyph coverage determines which characters can be recovered.
   * The font and its acyclic fallback chain must remain alive and unchanged.
   * All configured fallback nodes are searched before '?' substitution.
   * Only assets referenced by Composition are linked; selecting the same
   * resource for primary and fallback does not duplicate glyph data. */
  const lv_font_t *fallback_font;
} hap_esp32_lvgl_renderer_config_t;

#define HAP_ESP32_LVGL_RENDERER_CONFIG_WITH_FALLBACK_INITIALIZER(             \
    renderer_id_, provider_, slots_, slot_count_, caption_, body_, title_, numeric_, fallback_) \
  {(uint32_t)sizeof(hap_esp32_lvgl_renderer_config_t),                        \
   HAP_ESP32_LVGL_RENDERER_CONFIG_VERSION,                                    \
   (renderer_id_),                                                            \
   (provider_),                                                               \
   (slots_),                                                                  \
   (slot_count_),                                                             \
   NULL,                                                                      \
   UINT32_C(0),                                                               \
   NULL,                                                                      \
   UINT32_C(0),                                                               \
   NULL,                                                                      \
   UINT32_C(0),                                                               \
   HAP_ESP32_LVGL_RENDERER_MAX_OBJECT_COUNT,                                  \
   UINT32_C(40),                                                              \
   UINT32_C(2),                                                               \
   UINT32_C(0),                                                               \
   UINT32_C(4),                                                               \
   UINT32_C(0),                                                               \
   INT32_C(5),                                                                \
   UINT32_C(8192),                                                            \
   INT32_C(-1),                                                               \
   UINT32_C(0),                                                               \
   UINT32_C(5),                                                               \
   UINT32_C(1000), {(caption_), (body_), (title_), (numeric_)}, NULL, NULL, UINT32_C(0), NULL, (fallback_)}

#define HAP_ESP32_LVGL_RENDERER_CONFIG_WITH_FONTS_INITIALIZER(                \
    renderer_id_, provider_, slots_, slot_count_, caption_, body_, title_, numeric_) \
  HAP_ESP32_LVGL_RENDERER_CONFIG_WITH_FALLBACK_INITIALIZER(                   \
      renderer_id_, provider_, slots_, slot_count_, caption_, body_, title_, numeric_, \
      &hap_instrument_font_16)

#define HAP_ESP32_LVGL_RENDERER_CONFIG_INITIALIZER(                           \
    renderer_id_, provider_, slots_, slot_count_)                            \
  HAP_ESP32_LVGL_RENDERER_CONFIG_WITH_FONTS_INITIALIZER(                      \
      renderer_id_, provider_, slots_, slot_count_,                          \
      NULL, NULL, NULL, NULL)

/*
 * Creates one ESP32 LVGL 8.4 Renderer Adapter.
 *
 * The returned object is the existing hap_display_renderer_t and is passed to
 * HAP Display; no LVGL-specific lifecycle or native handle is exposed. Create
 * validates and copies the complete Composition contract but does not start
 * LVGL or access the Device Provider. Physical bounds, RGB565 support and
 * transfer limits are validated during Renderer start after provider get_info.
 *
 * Content-identical layers retain their LVGL objects and styles. Static Scenes
 * translated as a whole may reuse an RGB565 snapshot in PSRAM (including their
 * offscreen content). Unrotated snapshots are clipped/copied directly into
 * Target buffers, without a second LVGL rasterization or timer refresh. The
 * normal Target submission and completion barriers remain in force. Snapshot
 * storage is bounded by the Scene's drawn extent and LVGL image dimensions.
 * No PSRAM/allocation failure uses ordinary rendering.
 * Content/order/layout/effect changes invalidate the snapshot. Animated layers,
 * animated assets and scrolling text are rendered live. This optimization does
 * not change Scene acceptance, output authorization or completion barriers.
 * Reset/Stop release the snapshot and the retained Scene on the LVGL worker.
 *
 * A process may own only one live HAP LVGL Renderer because LVGL global state,
 * Tick and Worker have one owner. A second create returns
 * HAP_ERROR_ALREADY_EXISTS until the first Renderer is destroyed.
 *
 * out_renderer is set to NULL on every failure. Invalid values or mapping
 * relationships return HAP_ERROR_INVALID_ARGUMENT; unsupported structure
 * versions, Layer kinds or physical capabilities return HAP_ERROR_UNSUPPORTED;
 * duplicate logical names return HAP_ERROR_ALREADY_EXISTS; allocation failure
 * returns HAP_ERROR_NO_MEMORY.
 *
 * On success the Renderer owns device_provider and destroys it from its own
 * destroy operation. Composition then transfers the Renderer to
 * hap_bootstrap_display_create(). Lifecycle is managed only through the HAP
 * Display start -> activate -> quiesce -> stop -> destroy sequence.
 */
hap_status_t hap_esp32_bootstrap_lvgl_renderer_create(
    const hap_esp32_lvgl_renderer_config_t *config,
    hap_display_renderer_t **out_renderer);

#ifdef __cplusplus
}
#endif

#endif
