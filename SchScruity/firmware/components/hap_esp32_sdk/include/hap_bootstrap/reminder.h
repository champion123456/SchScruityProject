/* Reminder Bootstrap -- dependency composition and owner lifecycle. */
#ifndef HAP_BOOTSTRAP_REMINDER_H
#define HAP_BOOTSTRAP_REMINDER_H

#include <hap/reminder.h>
#include <hap/settings.h>
#include <hap/time.h>
#include <hap_extension/reminder/scheduler.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_REMINDER_CONFIG_VERSION UINT32_C(1)

typedef uint32_t hap_reminder_overdue_policy_t;
#define HAP_REMINDER_OVERDUE_DELIVER UINT32_C(1)
#define HAP_REMINDER_OVERDUE_EXPIRE UINT32_C(2)

/* All dependencies borrowed until destroy; RTC and Settings must be started
 * before start. Scheduler and setting_id are exclusively assigned to this
 * instance. No service-owned thread or audio buffer. Configuration is copied.
 * Required capacities/timeouts/poll interval and attempts must be nonzero.
 * No implicit defaults. max_lateness_seconds is used by OVERDUE_EXPIRE only.
 * The store must support an atomic value of 64 +
 * capacity*(112+max_payload_bytes) bytes in the worst case; CAPACITY from
 * writes is propagated before publication. Allocated RAM is bounded by two
 * record arrays, two payload arrays, one encoded blob and a single candidate
 * payload. Capacity changes are accepted at start only when every stored
 * record/payload fits; incompatible data is not erased. */
typedef struct {
  uint32_t size;
  uint32_t version;
  hap_rtc_t *rtc;
  hap_clock_t *clock;
  hap_settings_store_t *settings;
  hap_reminder_scheduler_t *scheduler;
  hap_setting_id_t setting_id;
  /* Maximum number of stored records; must be nonzero. */
  uint32_t capacity;
  /* Maximum opaque content length per record, in bytes; must be nonzero. */
  uint32_t max_payload_bytes;
  /* Candidate lifetimes in milliseconds; both must be nonzero. */
  uint32_t confirmation_timeout_ms;
  uint32_t clock_confirmation_timeout_ms;
  /* Output-attempt budget per occurrence (ONCE: lifetime); must be nonzero. */
  uint32_t max_delivery_attempts;
  /* Seconds after successful output; zero disables unacknowledged retries. */
  uint32_t unacked_retry_seconds;
  /* Seconds after failed output; zero disables failure retries. */
  uint32_t failed_retry_seconds;
  hap_reminder_overdue_policy_t overdue_policy;
  /* EXPIRE only: expire when lateness exceeds this many seconds (zero valid). */
  uint32_t max_lateness_seconds;
  /* Nonzero owner polling bound, in milliseconds; the caller enforces it. */
  uint32_t max_poll_interval_ms;
} hap_reminder_config_t;

#define HAP_REMINDER_CONFIG_INITIALIZER                                      \
  {(uint32_t)sizeof(hap_reminder_config_t), HAP_REMINDER_CONFIG_VERSION,     \
   NULL, NULL, NULL, NULL, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}

/* Passive allocation only; out is NULL on failure, dependencies not consumed.
 */
hap_status_t hap_bootstrap_reminder_create(
    const hap_reminder_config_t *config, hap_reminder_t **out);

/* Loads records; invalid RTC is a successful UNTRUSTED start, permitting query,
 * cancel and clock confirmation. Invalid/corrupt stored data fails unchanged.
 * A scheduler start failure leaves the service passive and retryable.
 * After COMMIT_UNKNOWN, start requires the Settings Provider to have recovered
 * enough to read authoritative storage. It clears uncertainty only after
 * loading, record recovery and scheduler startup succeed. If the Provider
 * remains unavailable, start fails and the service stays passive; follow the
 * Provider's platform recovery contract, which may require device reboot. */
hap_status_t hap_bootstrap_reminder_start(hap_reminder_t *reminder);

/* In-flight physical output must complete first (WOULD_BLOCK). After
 * COMMIT_UNKNOWN, a valid delivery_complete reporting output ended permits
 * stop even when cached durable state still says CLAIMED. This does not prove
 * that completion was saved. Stop remains a Scheduler callback barrier.
 * STOPPING closes entry;
 * cancellation/stop failure retains resources, only stop retry is permitted.
 * Success is a callback barrier. Does not erase persisted records. */
hap_status_t hap_bootstrap_reminder_stop(hap_reminder_t *reminder);

/* Only passive/stopped. Releases borrowed dependencies on success. */
hap_status_t hap_bootstrap_reminder_destroy(hap_reminder_t *reminder);

#ifdef __cplusplus
}
#endif
#endif
