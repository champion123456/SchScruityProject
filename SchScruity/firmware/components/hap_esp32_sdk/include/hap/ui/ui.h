/* UI -- Product API for declarative display state and semantic actions. */
#ifndef HAP_UI_UI_H
#define HAP_UI_UI_H

#include <stdint.h>

#include <hap/error.h>
#include <hap/media/frame.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_UI_NAME_MAX_BYTES UINT32_C(95)
#define HAP_UI_STRING_MAX_BYTES UINT32_C(1023)

typedef struct hap_ui hap_ui_t;

/* Replaces active-page heatmap/sparkline samples, copied under UI lock.
 * Count must equal the document's count (1..24); values <= configured maximum.
 * Does not present. Invalid input leaves all samples unchanged. */
hap_status_t hap_ui_set_component_values(hap_ui_t *ui, const char *component_id,
                                          const uint16_t *values, uint32_t count);

#define HAP_UI_VISUAL_NORMAL UINT32_C(0)
#define HAP_UI_VISUAL_PRESSED UINT32_C(1)
#define HAP_UI_VISUAL_SELECTED UINT32_C(2)
#define HAP_UI_VISUAL_DISABLED UINT32_C(3)

/* Sets an active-page component's visual state (0..3), copied under UI lock.
 * Does not present or dispatch an action. Input integration must set/release
 * PRESSED explicitly and call present; UI owns no touch timer. DISABLED
 * rejects hap_ui_activate_component(). Selection survives page changes. */
hap_status_t hap_ui_set_component_visual_state(hap_ui_t *ui,
                                                const char *component_id,
                                                uint32_t state);

typedef struct {
  const char *action_id;
  uint32_t action_id_bytes;
  const char *component_id;
  uint32_t component_id_bytes;
} hap_ui_action_t;

typedef void (*hap_ui_action_handler_fn)(void *context,
                                         const hap_ui_action_t *action);

/* State keys referenced by bindings in the UI document. Values are copied. */
hap_status_t hap_ui_state_set_string(hap_ui_t *ui, const char *key,
                                     const char *value);
hap_status_t hap_ui_state_set_u32(hap_ui_t *ui, const char *key,
                                  uint32_t value);

/* Retains frame until replaced, cleared or UI destruction. */
hap_status_t hap_ui_state_set_frame(hap_ui_t *ui, const char *key,
                                    hap_media_frame_t *frame);
hap_status_t hap_ui_state_clear(hap_ui_t *ui, const char *key);

/* Selects an existing page. Call hap_ui_present() to submit it. */
hap_status_t hap_ui_set_page(hap_ui_t *ui, const char *page_id);

/* Builds and submits one complete Display Scene from the latest UI state. */
hap_status_t hap_ui_present(hap_ui_t *ui, uint32_t timeout_ms);

/*
 * Routes an already-recognized component activation to Product. Input and
 * touch adapters call this with a document component id; UI never exposes an
 * LVGL event or executes business behavior itself.
 */
hap_status_t hap_ui_activate_component(hap_ui_t *ui,
                                       const char *component_id);

#ifdef __cplusplus
}
#endif

#endif
