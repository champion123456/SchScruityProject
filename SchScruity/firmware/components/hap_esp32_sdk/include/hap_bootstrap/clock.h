/* Composition owns calibration and any persistent RTC transaction. */
#ifndef HAP_BOOTSTRAP_WALL_CLOCK_H
#define HAP_BOOTSTRAP_WALL_CLOCK_H
#include <hap/clock.h>
#include <hap/rtc.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Passive create borrows monotonic until destroy; starts invalid. No worker.
 * The injected clock callback must be nonblocking and monotonic. */
hap_status_t hap_bootstrap_wall_clock_create(hap_clock_t *, hap_wall_clock_t **);
/* Publish only after the owner's durable calibration/RTC transaction succeeds.
 * sampled_monotonic_us belongs to the same clock and cannot be in the future.
 * Every successful publish/invalidate increments generation. Thread safe. */
hap_status_t hap_bootstrap_wall_clock_set(hap_wall_clock_t *, int64_t utc_us,
                                        uint64_t sampled_monotonic_us);
hap_status_t hap_bootstrap_wall_clock_invalidate(hap_wall_clock_t *);
/* Owner first stops all borrowers/calls; failed destroy retains the object. */
hap_status_t hap_bootstrap_wall_clock_destroy(hap_wall_clock_t *);
/* Gregorian years 1..9999, UTC offset zero, without process-global clock state.
 * to_calendar floors fractional seconds, including negative epoch values. */
hap_status_t hap_bootstrap_utc_from_calendar(const hap_rtc_time_t *, int64_t *utc_us);
hap_status_t hap_bootstrap_utc_to_calendar(int64_t utc_us, hap_rtc_time_t *);
#ifdef __cplusplus
}
#endif
#endif
