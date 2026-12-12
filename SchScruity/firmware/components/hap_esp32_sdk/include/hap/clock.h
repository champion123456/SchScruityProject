/* UTC clock anchored to an injected monotonic clock. */
#ifndef HAP_WALL_CLOCK_H
#define HAP_WALL_CLOCK_H
#include <hap/time.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct hap_wall_clock hap_wall_clock_t;
#define HAP_UTC_MIN_US (-INT64_C(62135596800000000))
#define HAP_UTC_END_US INT64_C(253402300800000000)
typedef struct {
  uint32_t size, version;
  uint64_t monotonic_us;
  int64_t utc_us;
  uint64_t generation;
  uint32_t valid;
} hap_wall_clock_snapshot_t;
#define HAP_WALL_CLOCK_SNAPSHOT_INITIALIZER {sizeof(hap_wall_clock_snapshot_t), 1, 0, 0, 0, 0}
/* Thread safe, bounded try-lock: WOULD_BLOCK leaves output unchanged. Invalid
 * clocks still return monotonic time and valid=0. UTC is Unix microseconds;
 * range is [HAP_UTC_MIN_US, HAP_UTC_END_US), Gregorian years 1..9999.
 * Hardware RTC ranges are enforced by the selected RTC Provider. */
hap_status_t hap_wall_clock_get(hap_wall_clock_t *, hap_wall_clock_snapshot_t *);
#ifdef __cplusplus
}
#endif
#endif
