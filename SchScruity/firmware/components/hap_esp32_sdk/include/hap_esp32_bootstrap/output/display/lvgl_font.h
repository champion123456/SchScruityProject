/* LVGL font composition for native pages and the HAP Renderer. */
#ifndef HAP_ESP32_BOOTSTRAP_OUTPUT_DISPLAY_LVGL_FONT_H
#define HAP_ESP32_BOOTSTRAP_OUTPUT_DISPLAY_LVGL_FONT_H

#include <stdint.h>
#include <lvgl.h>
#include <hap/error.h>

/* Each SDK contains one ABI, not a runtime version dispatcher. Versioned
 * symbols reject a Consumer that accidentally links the other LVGL archive. */
#if LVGL_VERSION_MAJOR == 8 && LVGL_VERSION_MINOR == 4 && LVGL_VERSION_PATCH == 0
#if LV_USE_USER_DATA != 1 || LV_USE_LARGE_COORD != 0
#error "HAP LVGL 8.4 fonts require USER_DATA=1 and LARGE_COORD=0"
#endif
#define hap_esp32_lvgl_font_create hap_esp32_lvgl84_font_create
#define hap_esp32_lvgl_font_get hap_esp32_lvgl84_font_get
#define hap_esp32_lvgl_font_destroy hap_esp32_lvgl84_font_destroy
#define hap_instrument_font_14 hap_lvgl84_instrument_font_14
#define hap_instrument_font_16 hap_lvgl84_instrument_font_16
#define hap_instrument_font_24 hap_lvgl84_instrument_font_24
#define hap_instrument_font_40 hap_lvgl84_instrument_font_40
#elif LVGL_VERSION_MAJOR == 9 && LVGL_VERSION_MINOR == 5 && LVGL_VERSION_PATCH == 0
#define hap_esp32_lvgl_font_create hap_esp32_lvgl95_font_create
#define hap_esp32_lvgl_font_get hap_esp32_lvgl95_font_get
#define hap_esp32_lvgl_font_destroy hap_esp32_lvgl95_font_destroy
#define hap_instrument_font_14 hap_lvgl95_instrument_font_14
#define hap_instrument_font_16 hap_lvgl95_instrument_font_16
#define hap_instrument_font_24 hap_lvgl95_instrument_font_24
#define hap_instrument_font_40 hap_lvgl95_instrument_font_40
#else
#error "HAP font composition supports LVGL 8.4.0 or 9.5.0"
#endif
#if LV_USE_FONT_COMPRESSED != 1 || LV_FONT_FMT_TXT_LARGE != 1
#error "HAP built-in fonts require LV_USE_FONT_COMPRESSED=1 and LV_FONT_FMT_TXT_LARGE=1"
#endif

#ifdef __cplusplus
extern "C" {
#endif

/* Optional, shared read-only resources. Only referenced sizes are linked.
 * ASCII, GB2312's 6763 Han characters and common Chinese punctuation;
 * these are not full Unicode fonts. Default choice is 16 px. */
extern const lv_font_t hap_instrument_font_14;
extern const lv_font_t hap_instrument_font_16;
extern const lv_font_t hap_instrument_font_24;
extern const lv_font_t hap_instrument_font_40;

typedef struct hap_esp32_lvgl_font hap_esp32_lvgl_font_t;

#define HAP_ESP32_LVGL_FONT_CONFIG_VERSION UINT32_C(1)
/* Borrowed until destroy: primary (optional), its existing acyclic chain,
 * then fallback (required) and its acyclic chain. All font objects and their
 * data must remain alive; do not change the chains while the handle exists.
 * primary == fallback reuses that chain. Fallback must contain a real '?'.
 * Callbacks receive their original font identity, including bitmap/release
 * callbacks. Font data is never copied or modified; native glyph caches may
 * still be updated by their own callbacks.
 * Missing glyphs use '?' from fallback without rewriting label text. Only
 * the first missing codepoint per handle generates a debug warning; normal
 * fallback is silent. There is no dialog, display task or device ownership.
 * Each glyph keeps its font's size; line height includes the whole chain's
 * ascent/descent. The component does not scale or download fonts. */
typedef struct {
  uint32_t size;
  uint32_t version;
  const lv_font_t *primary;
  const lv_font_t *fallback;
} hap_esp32_lvgl_font_config_t;

#define HAP_ESP32_LVGL_FONT_CONFIG_INITIALIZER(primary_, fallback_) \
  {(uint32_t)sizeof(hap_esp32_lvgl_font_config_t), \
   HAP_ESP32_LVGL_FONT_CONFIG_VERSION, (primary_), (fallback_)}

/* Creates an owned font handle; out_font is NULL on failure. Does not start
 * LVGL or acquire a display. Source fonts must already support descriptor
 * queries (initialize their backend first if required). INVALID_ARGUMENT for
 * NULL fallback, invalid size or absent '?'; UNSUPPORTED for config version;
 * NO_MEMORY for allocation failure. Use the existing LVGL owner/lock to
 * serialize create, label access/drawing and destroy, as for native fonts. */
hap_status_t hap_esp32_lvgl_font_create(
    const hap_esp32_lvgl_font_config_t *config,
    hap_esp32_lvgl_font_t **out_font);

/* Borrowed native font for lv_obj_set_style_text_font(), valid until destroy.
 * NULL handle returns NULL. Native pages retain their current LVGL owner and
 * UTF-8 validation; a glyph callback cannot validate the original byte stream. */
const lv_font_t *hap_esp32_lvgl_font_get(const hap_esp32_lvgl_font_t *font);

/* Detach/delete every label/style using the native font and finish outstanding
 * draws/glyph releases before destroy. NULL is a no-op. Frees only the handle's
 * descriptors, never source fonts, LVGL, labels or the display. */
void hap_esp32_lvgl_font_destroy(hap_esp32_lvgl_font_t *font);

#ifdef __cplusplus
}
#endif
#endif
