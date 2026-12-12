/* Horizontal page motion; the product owns page content and selection. */
#ifndef HAP_INPUT_PAGER_H
#define HAP_INPUT_PAGER_H
#include <hap/input/touch.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct hap_pager hap_pager_t;
typedef struct {
  uint32_t size, version, page_count, page_width, selected_page;
} hap_pager_config_t;
#define HAP_PAGER_CONFIG_INITIALIZER {sizeof(hap_pager_config_t), 1, 0, 0, 0}
typedef struct {
  uint32_t size, version;
  int32_t offset_x; /* Translation relative to configured selected_page. */
  uint32_t selected_page, pressed, moving;
} hap_pager_status_t;
#define HAP_PAGER_STATUS_INITIALIZER {sizeof(hap_pager_status_t), 1, 0, 0, 0, 0}
/* Configure cancels prior motion. Positive width/count, selected_page < count.
 * DOWN/MOVE/UP use logical touch coordinates; CANCEL returns to the configured
 * page. The product chooses gesture ownership, forwards its contact sequence,
 * and commits selection only once moving == pressed == 0. The controller owns
 * tracking, momentum and snapping, not page content, actions or physical output.
 * One ordinary product caller; calls may overlap the implementation's worker.
 * Finite timeout covers each call. A timed-out accepted call may finish later;
 * caller must query/reconfigure before starting another contact. Borrowed values
 * are copied before return, including timeout. Handle lifetime belongs to its
 * Composition owner; do not use during owner stop/destroy. */
hap_status_t hap_pager_configure(hap_pager_t *, const hap_pager_config_t *, uint32_t timeout_ms);
hap_status_t hap_pager_feed(hap_pager_t *, const hap_touch_event_t *, uint32_t timeout_ms);
hap_status_t hap_pager_get_status(hap_pager_t *, hap_pager_status_t *, uint32_t timeout_ms);
#ifdef __cplusplus
}
#endif
#endif
