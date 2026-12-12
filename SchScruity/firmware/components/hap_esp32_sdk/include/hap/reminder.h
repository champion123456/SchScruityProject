/* Reminder -- confirmed UTC/relative reminders and acknowledged delivery. */
#ifndef HAP_REMINDER_H
#define HAP_REMINDER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include <hap/rtc.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_REMINDER_VERSION UINT32_C(1)

typedef struct hap_reminder hap_reminder_t;

typedef uint64_t hap_reminder_id_t;
typedef uint64_t hap_reminder_token_t;
typedef uint64_t hap_reminder_scope_t;

typedef uint32_t hap_reminder_kind_t;
#define HAP_REMINDER_ABSOLUTE UINT32_C(1)
#define HAP_REMINDER_RELATIVE UINT32_C(2)

typedef uint32_t hap_reminder_recurrence_kind_t;
#define HAP_REMINDER_ONCE UINT32_C(0)
#define HAP_REMINDER_INTERVAL UINT32_C(1)
#define HAP_REMINDER_DAILY UINT32_C(2)
#define HAP_REMINDER_WEEKLY UINT32_C(3)

/* INTERVAL uses positive interval_seconds and the first due UTC as its phase.
 * DAILY/WEEKLY use local_second_of_day (0..86399), a fixed UTC offset
 * (-840..840 minutes), and WEEKLY weekday_mask (bit 0 Monday..bit 6 Sunday).
 * DAILY requires weekday_mask zero. Unused fields must be zero. No DST.
 * ONCE is the zero value; all other fields must be zero. */
typedef struct {
  uint32_t size;
  uint32_t version;
  hap_reminder_recurrence_kind_t kind;
  uint32_t interval_seconds;
  int32_t utc_offset_minutes;
  uint32_t local_second_of_day;
  uint32_t weekday_mask;
} hap_reminder_recurrence_t;

#define HAP_REMINDER_RECURRENCE_INITIALIZER                                  \
  {(uint32_t)sizeof(hap_reminder_recurrence_t), HAP_REMINDER_VERSION, 0,       \
   0, 0, 0, 0}

typedef uint32_t hap_reminder_state_t;
#define HAP_REMINDER_ARMED UINT32_C(1)
#define HAP_REMINDER_CLAIMED UINT32_C(2)
#define HAP_REMINDER_WAIT_ACK UINT32_C(3)
#define HAP_REMINDER_FAILED UINT32_C(4)
#define HAP_REMINDER_EXHAUSTED UINT32_C(5)
#define HAP_REMINDER_EXPIRED UINT32_C(6)

typedef uint32_t hap_reminder_delivery_result_t;
#define HAP_REMINDER_DELIVERED UINT32_C(1)
#define HAP_REMINDER_DELIVERY_FAILED UINT32_C(2)

typedef uint32_t hap_reminder_clock_state_t;
#define HAP_REMINDER_CLOCK_UNTRUSTED UINT32_C(0)
#define HAP_REMINDER_CLOCK_READY UINT32_C(1)
#define HAP_REMINDER_CLOCK_RECONCILE_REQUIRED UINT32_C(2)

typedef uint32_t hap_reminder_lifecycle_t;
#define HAP_REMINDER_PASSIVE UINT32_C(0)
#define HAP_REMINDER_STARTED UINT32_C(1)
#define HAP_REMINDER_STOPPING UINT32_C(2)

/* All service calls are owner-serialized, ordinary-task-only; never call from
 * a scheduler callback. Structures require initialized size/version (larger
 * size is accepted). Unknown version returns UNSUPPORTED. Failure leaves output
 * unchanged except the required payload_bytes on BUFFER_TOO_SMALL and status
 * reads. COMMIT_UNKNOWN means storage may contain the old or new complete
 * snapshot. The instance then rejects all ordinary operations and queries
 * with COMMIT_UNKNOWN rather than exposing cached state. End any physical
 * delivery via delivery_complete, then stop. Once the Settings Provider has
 * recovered, start reloads authoritative storage before deciding whether to
 * retry the original request. Provider recovery may require a device reboot;
 * stop/start of this instance alone does not guarantee recovery. No record
 * is erased automatically. UTC seconds are signed Unix seconds, restricted
 * to years 1..9999.
 * Payload is opaque, copied before successful return, and never truncated. */
typedef struct {
  uint32_t size;
  uint32_t version;
  hap_reminder_id_t id; /* zero creates; nonzero updates an existing record */
  hap_reminder_kind_t kind;
  int64_t due_utc_seconds; /* ABSOLUTE only; delay_seconds must be zero */
  uint32_t delay_seconds; /* RELATIVE only; positive, due_utc_seconds zero */
  const void *payload;
  uint32_t payload_bytes;
  /* Optional tail: old request sizes mean ONCE. Use the initializer.
   * Recurrence requires ABSOLUTE. INTERVAL uses a future due_utc_seconds;
   * DAILY/WEEKLY require due_utc_seconds=0 and select the next future slot.
   * delay_seconds is zero. Preview/confirm recalculates calendar first due.
   * Updating replaces the recurrence, preserving the current attempt budget. */
  hap_reminder_recurrence_t recurrence;
} hap_reminder_request_t;

#define HAP_REMINDER_REQUEST_INITIALIZER                                     \
  {(uint32_t)sizeof(hap_reminder_request_t), HAP_REMINDER_VERSION, 0, 0, 0,  \
   0, NULL, 0, HAP_REMINDER_RECURRENCE_INITIALIZER}

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_reminder_id_t id;
  uint64_t revision;
  hap_reminder_kind_t kind;
  hap_reminder_state_t state;
  int64_t original_due_utc_seconds;
  int64_t due_utc_seconds;
  uint32_t attempts;
  uint32_t payload_bytes;
} hap_reminder_record_t;

#define HAP_REMINDER_RECORD_INITIALIZER                                      \
  {(uint32_t)sizeof(hap_reminder_record_t), HAP_REMINDER_VERSION, 0, 0, 0,   \
   0, 0, 0, 0, 0}

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_reminder_id_t id;
  uint64_t revision;
  hap_reminder_token_t token;
} hap_reminder_receipt_t;

#define HAP_REMINDER_RECEIPT_INITIALIZER                                     \
  {(uint32_t)sizeof(hap_reminder_receipt_t), HAP_REMINDER_VERSION, 0, 0, 0}

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_reminder_record_t record;
  hap_reminder_receipt_t receipt;
} hap_reminder_delivery_t;

#define HAP_REMINDER_DELIVERY_INITIALIZER                                    \
  {(uint32_t)sizeof(hap_reminder_delivery_t), HAP_REMINDER_VERSION,          \
   HAP_REMINDER_RECORD_INITIALIZER, HAP_REMINDER_RECEIPT_INITIALIZER}

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_reminder_token_t token;
  hap_reminder_scope_t scope;
  uint64_t expires_monotonic_us;
  hap_reminder_kind_t kind;
  int64_t estimated_due_utc_seconds;
} hap_reminder_draft_t;

#define HAP_REMINDER_DRAFT_INITIALIZER                                       \
  {(uint32_t)sizeof(hap_reminder_draft_t), HAP_REMINDER_VERSION, 0, 0, 0,    \
   0, 0}

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_reminder_token_t token;
  hap_reminder_scope_t scope;
  hap_rtc_time_t candidate_utc;
  uint64_t sampled_monotonic_us;
  uint64_t expires_monotonic_us;
} hap_reminder_clock_draft_t;

#define HAP_REMINDER_CLOCK_DRAFT_INITIALIZER                                 \
  {(uint32_t)sizeof(hap_reminder_clock_draft_t), HAP_REMINDER_VERSION, 0,    \
   0, HAP_RTC_TIME_INITIALIZER, 0, 0}

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_reminder_clock_state_t state;
  int64_t utc_seconds; /* only valid in READY; zero on read failure */
  hap_status_t last_error; /* UNTRUSTED retains its cause until reconciliation. */
  bool unknown_elapsed_paused; /* recovered intent has unknown offline time */
} hap_reminder_clock_status_t;

#define HAP_REMINDER_CLOCK_STATUS_INITIALIZER                                \
  {(uint32_t)sizeof(hap_reminder_clock_status_t), HAP_REMINDER_VERSION, 0,   \
   0, HAP_OK, false}

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_reminder_lifecycle_t lifecycle;
  bool delivery_paused;
  bool scheduler_degraded;
  hap_status_t scheduler_error;
  uint64_t table_version;
} hap_reminder_status_t;

#define HAP_REMINDER_STATUS_INITIALIZER                                      \
  {(uint32_t)sizeof(hap_reminder_status_t), HAP_REMINDER_VERSION, 0, false,  \
   false, HAP_OK, 0}

typedef struct {
  uint32_t size;
  uint32_t version;
  uint64_t table_version; /* zero starts a new page sequence */
  uint32_t position;
} hap_reminder_cursor_t;

#define HAP_REMINDER_CURSOR_INITIALIZER                                      \
  {(uint32_t)sizeof(hap_reminder_cursor_t), HAP_REMINDER_VERSION, 0, 0}

/* Preview is RAM-only; the two candidate types coexist, one of each per
 * service. Scope is an opaque caller-selected interaction ID. Tokens never
 * wrap/reuse within an instance. Confirm requires matching scope/token before
 * the monotonic deadline. Relative duration starts at commit, not preview.
 * Invalidated or mismatched candidates return NOT_FOUND; expired candidates
 * return TIMEOUT. */
hap_status_t hap_reminder_preview(
    hap_reminder_t *reminder, hap_reminder_scope_t scope,
    const hap_reminder_request_t *request, hap_reminder_draft_t *out);

hap_status_t hap_reminder_confirm(
    hap_reminder_t *reminder, hap_reminder_scope_t scope,
    hap_reminder_token_t token, hap_reminder_id_t *out_id);

/* Reject matches either candidate type exactly. invalidate clears both in
 * scope. */
hap_status_t hap_reminder_reject(
    hap_reminder_t *reminder, hap_reminder_scope_t scope,
    hap_reminder_token_t token);

hap_status_t hap_reminder_invalidate_scope(
    hap_reminder_t *reminder, hap_reminder_scope_t scope);

/* Preview validates Gregorian UTC; confirm adds actual elapsed monotonic time.
 * An intent is committed before writing RTC. Any subsequent failure blocks
 * delivery until a new trusted confirmation; it never claims RTC rolled back.
 */
hap_status_t hap_reminder_clock_preview(
    hap_reminder_t *reminder, hap_reminder_scope_t scope,
    const hap_rtc_time_t *candidate_utc, hap_reminder_clock_draft_t *out);

hap_status_t hap_reminder_clock_confirm(
    hap_reminder_t *reminder, hap_reminder_scope_t scope,
    hap_reminder_token_t token);

/*
 * Before an external RTC correction, commit the recovery intent and suspend
 * delivery. Requires READY and no in-flight receipt (otherwise INVALID_STATE
 * or WOULD_BLOCK). Only after HAP_OK may the owner change RTC. Does not write
 * RTC. Failure preserves the previous records; the caller must not change RTC.
 * Invalidates both preview candidates on success. A second prepare returns
 * INVALID_STATE until reconcile or a trusted clock confirmation completes.
 */
hap_status_t hap_reminder_clock_prepare_update(hap_reminder_t *reminder);

/*
 * Complete an external update prepared in this running instance, or resume
 * reads after a transient RTC failure without changing its time base. Requires
 * no in-flight receipt. Includes time elapsed since prepare in relative/retry
 * waits. On commit failure the prepared intent remains durable and retryable.
 * An RTC write failure must first be resolved by the owner: reconcile trusts
 * the current readable RTC. A new clock preview/confirm may instead supply a
 * trusted replacement time. After stop/start or reboot, a pending intent can
 * only be resolved by a new trusted clock preview/confirm; rereading RTC is
 * insufficient because offline elapsed time is unknown. External corrections
 * without a successful prepare have no crash-safe recovery guarantee.
 */
hap_status_t hap_reminder_clock_reconcile(hap_reminder_t *reminder);

hap_status_t hap_reminder_clock_get(
    hap_reminder_t *reminder, hap_reminder_clock_status_t *out_status);

/* put requires READY and future due time (calendar recurrence computes it). Updates retain the current occurrence attempt
 * count and invalidate prior completion receipts. A claimed record cannot be
 * updated/cancelled/snoozed (WOULD_BLOCK). Settings commit precedes
 * publication; a scheduler failure after commit is reported separately by
 * get_status. */
hap_status_t hap_reminder_put(
    hap_reminder_t *reminder, const hap_reminder_request_t *request,
    hap_reminder_id_t *out_id);

hap_status_t hap_reminder_cancel(
    hap_reminder_t *reminder, hap_reminder_id_t id);

hap_status_t hap_reminder_get(
    hap_reminder_t *reminder, hap_reminder_id_t id,
    hap_reminder_record_t *out, void *payload, uint32_t capacity);

/* Changes during pagination return INVALID_STATE; reset the cursor to restart.
 * Empty/end page succeeds with count zero. IDs are not array indexes. */
hap_status_t hap_reminder_list(
    hap_reminder_t *reminder, hap_reminder_cursor_t *cursor,
    hap_reminder_id_t *ids, uint32_t capacity, uint32_t *out_count);

/* Owner calls poll at its configured maximum interval even without wakeups.
 * Monotonic relative timers cannot fire early due to wall-clock changes. */
hap_status_t hap_reminder_poll(hap_reminder_t *reminder);

hap_status_t hap_reminder_get_status(
    hap_reminder_t *reminder, hap_reminder_status_t *out_status);

hap_status_t hap_reminder_set_delivery_paused(
    hap_reminder_t *reminder, bool paused);

/* Earliest actual target then ID wins. One in-flight receipt per service.
 * Persist CLAIMED and attempts+1 before returning bytes. Paused/no due returns
 * NOT_FOUND; an existing receipt returns WOULD_BLOCK. Insufficient buffer only
 * sets out.record.payload_bytes, consumes no attempt and claims nothing. */
hap_status_t hap_reminder_take_due(
    hap_reminder_t *reminder, hap_reminder_delivery_t *out, void *payload,
    uint32_t capacity);

/* DELIVERED means output completed, not user acknowledgement. Exact duplicate
 * completion succeeds; conflicting/stale completion returns INVALID_STATE.
 * Known failed commits leave the receipt live for retry. Retry budget is
 * never reset within an occurrence.
 * On COMMIT_UNKNOWN, or if another transaction already made storage uncertain,
 * an otherwise valid receipt still records the owner's physical-output-ended
 * barrier in RAM, but returns COMMIT_UNKNOWN without claiming durable success.
 * This permits stop/start recovery; invalid/stale receipts cannot release that
 * barrier. Call only after output is actually ended/drained, including failure.
 * If RTC is unavailable, completion still commits and releases the receipt;
 * retry remaining time is suspended until trusted-clock reconciliation. */
hap_status_t hap_reminder_delivery_complete(
    hap_reminder_t *reminder, const hap_reminder_receipt_t *receipt,
    hap_reminder_delivery_result_t result);

/* Recurrence is durable and shares the record ID across occurrences.
 * Each new occurrence resets attempts/delivery and increments revision.
 * original_due_utc_seconds identifies its scheduled slot; due_utc_seconds may
 * instead reflect retry/snooze. Only one occurrence per record is active.
 * At the next slot, poll closes any nonclaimed previous occurrence, including
 * WAIT_ACK, retries and snooze. In-flight output is never invalidated.
 * Missed slots coalesce to the latest due slot; OVERDUE_EXPIRE skips that slot
 * if beyond max_lateness_seconds. No catch-up burst. ACK/exhaustion/failure
 * without retries advance to the next strictly future slot. At year 9999's
 * end the record remains EXPIRED. Cancel removes the entire series.
 * Calendar and interval slots use RTC UTC (interval phase survives reboot and
 * clock correction); retry/snooze retain the existing monotonic semantics.
 * A backward clock correction never replays an earlier occurrence.
 * Getter returns ONCE for a nonrecurring record. */
hap_status_t hap_reminder_get_recurrence(
    hap_reminder_t *reminder, hap_reminder_id_t id,
    hap_reminder_recurrence_t *out);

/* ACK advances an already delivered recurring record to its next future slot;
 * for ONCE it removes an already delivered record (including pending retry), never
 * a reminder that has not been delivered. Claimed records return WOULD_BLOCK.
 */
hap_status_t hap_reminder_ack(hap_reminder_t *reminder, hap_reminder_id_t id);

/* Positive delay; only a due, nonclaimed record with remaining attempt budget.
 * Future rescheduling uses put. Snooze preserves attempts and uses monotonic
 * time. */
hap_status_t hap_reminder_snooze(
    hap_reminder_t *reminder, hap_reminder_id_t id, uint32_t delay_seconds);

#ifdef __cplusplus
}
#endif
#endif
