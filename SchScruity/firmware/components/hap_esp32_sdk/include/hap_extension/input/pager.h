/* Optional page-motion implementation, independent of rendering technology. */
#ifndef HAP_EXTENSION_INPUT_PAGER_H
#define HAP_EXTENSION_INPUT_PAGER_H
#include <hap/input/pager.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct {
  uint32_t size, version;
  hap_status_t (*configure)(void *, const hap_pager_config_t *, uint32_t);
  hap_status_t (*feed)(void *, const hap_touch_event_t *, uint32_t);
  hap_status_t (*get_status)(void *, hap_pager_status_t *, uint32_t);
} hap_pager_ops_t;
/* Passive allocation, copies ops, borrows context. All three callbacks required.
 * Implementation enforces deadlines and copies inputs before a timed-out return.
 * Owner establishes its worker/callback barrier before destroying the wrapper;
 * this wrapper creates no task and does not own the implementation context. */
hap_status_t hap_pager_provider_create(const hap_pager_ops_t *, void *, hap_pager_t **);
void hap_pager_provider_destroy(hap_pager_t *);
#ifdef __cplusplus
}
#endif
#endif
