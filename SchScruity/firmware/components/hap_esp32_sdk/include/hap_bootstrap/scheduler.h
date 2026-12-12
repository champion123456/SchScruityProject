#ifndef HAP_BOOTSTRAP_SCHEDULER_H
#define HAP_BOOTSTRAP_SCHEDULER_H
#include <hap/scheduler.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Passive allocation, capacity 1..1024; clock borrowed until destroy.
 * Owner serializes calls and ends all access before destroy. */
hap_status_t hap_bootstrap_scheduler_create(hap_wall_clock_t *, uint32_t capacity, hap_scheduler_t **);
hap_status_t hap_bootstrap_scheduler_destroy(hap_scheduler_t *);
#ifdef __cplusplus
}
#endif
#endif
