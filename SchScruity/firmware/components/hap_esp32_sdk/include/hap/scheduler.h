/* Bounded one-shot scheduler; persistence and recurrence belong to Product. */
#ifndef HAP_SCHEDULER_H
#define HAP_SCHEDULER_H
#include <hap/clock.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct hap_scheduler hap_scheduler_t;
#define HAP_SCHEDULE_ENTRY_VERSION UINT32_C(2)
#define HAP_SCHEDULER_UTC_RECHECK_MS UINT32_C(250)
typedef enum { HAP_SCHEDULE_MONOTONIC, HAP_SCHEDULE_UTC } hap_schedule_basis_t;
typedef struct {
  uint32_t size, version;
  uint64_t id, revision;
  hap_schedule_basis_t basis;
  int64_t due_us; /* UTC: HAP_UTC_MIN_US..HAP_UTC_END_US-1; monotonic: 0..INT64_MAX. */
} hap_schedule_entry_t;
#define HAP_SCHEDULE_ENTRY_INITIALIZER {sizeof(hap_schedule_entry_t), HAP_SCHEDULE_ENTRY_VERSION, 0, 0, HAP_SCHEDULE_MONOTONIC, 0}
/* Copies entry. Nonzero id/revision. Replacing an id requires a strictly newer
 * revision; equal revision/content is idempotent; conflicting equal or older
 * revisions return ALREADY_EXISTS. No callback and no heap allocation. */
hap_status_t hap_scheduler_put(hap_scheduler_t *, const hap_schedule_entry_t *);
hap_status_t hap_scheduler_cancel(hap_scheduler_t *, uint64_t id, uint64_t revision);
/* Takes and removes the earliest due event, ties by id. UTC entries suspend
 * while UTC is invalid; monotonic entries continue. WOULD_BLOCK means none due.
 * Clock changes take effect at the next call; no hidden stale event queue.
 * All methods are bounded and serialized by their owner. The owner polls at
 * its required latency (or uses next_wait_ms to wait); this object has no task. */
hap_status_t hap_scheduler_take(hap_scheduler_t *, hap_schedule_entry_t *);
/* Snapshot wait budget, not an uninterruptible sleep instruction. The Owner
 * queues mutations and calibration notifications through its wakeable event
 * loop, then recomputes after every event. With any UTC entry (even when UTC
 * is invalid), the result is capped at HAP_SCHEDULER_UTC_RECHECK_MS so a clock
 * change cannot leave it asleep indefinitely. UINT32_MAX means no pending
 * entry; a new put must wake the Owner. Monotonic waits can be longer. */
hap_status_t hap_scheduler_next_wait_ms(hap_scheduler_t *, uint32_t *);
#ifdef __cplusplus
}
#endif
#endif
