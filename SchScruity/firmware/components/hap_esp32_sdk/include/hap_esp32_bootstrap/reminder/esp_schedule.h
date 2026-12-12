/* Reminder Scheduler -- ESP32 Composition factories for Espressif scheduling.
 */
#ifndef HAP_ESP32_BOOTSTRAP_REMINDER_ESP_SCHEDULE_H
#define HAP_ESP32_BOOTSTRAP_REMINDER_ESP_SCHEDULE_H

#include <hap_extension/reminder/scheduler.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct hap_esp32_reminder_schedule_runtime
    hap_esp32_reminder_schedule_runtime_t;
#define HAP_ESP32_REMINDER_SCHEDULER_CONFIG_VERSION UINT32_C(1)

typedef struct {
  uint32_t size;
  uint32_t version;
  const char *provider_id; /* Copied by the Scheduler factory. */
  hap_esp32_reminder_schedule_runtime_t *runtime;
} hap_esp32_reminder_scheduler_config_t;
#define HAP_ESP32_REMINDER_SCHEDULER_CONFIG_INITIALIZER(runtime_, id_)         \
  {(uint32_t)sizeof(hap_esp32_reminder_scheduler_config_t),                    \
   HAP_ESP32_REMINDER_SCHEDULER_CONFIG_VERSION, (id_), (runtime_)}

/*
 * Passive creation reserves the process-wide esp_schedule owner. A second live
 * runtime returns ALREADY_EXISTS. All runtime, scheduler and borrowing Reminder
 * service calls must be serialized on one owner task, never a timer
 * callback/ISR. Requires espressif/esp_schedule == 1.5.0 and its official ESP
 * timer port. The first scheduler start installs that port with persistence and
 * SNTP disabled. It uses a private monotonic time base only for relative waits;
 * it neither reads nor changes system wall time, TZ or RTC. Calendar validity
 * belongs to Reminder. A previously installed foreign port makes scheduler
 * start return INVALID_STATE. Port selection lasts for the process lifetime;
 * runtime destroy cannot switch it. Do not independently initialize/reconfigure
 * esp_schedule while this runtime is reserved. Native calendar schedules
 * require a separate, mutually exclusive composition using the official
 * component directly, or a custom Scheduler SPI. No Board, NVS namespace, audio
 * sink or new worker task is owned here. Failure clears a valid out pointer.
 * The runtime must outlive all its schedulers.
 */
hap_status_t hap_esp32_bootstrap_reminder_schedule_runtime_create(
    hap_esp32_reminder_schedule_runtime_t **out_runtime);

/* Refuses destroy while any scheduler exists. Success releases the reservation;
 * esp_schedule has no global deinit, so its stateless port table remains
 * installed. All per-scheduler timer resources have already been barriered and
 * released. */
hap_status_t hap_esp32_bootstrap_reminder_schedule_runtime_destroy(
    hap_esp32_reminder_schedule_runtime_t *runtime);

/*
 * Passive creation borrows runtime; start/stop are managed by Reminder
 * Bootstrap. The returned scheduler is destroyed using
 * hap_reminder_scheduler_destroy after its Reminder service has been destroyed.
 * No raw timer handle is exported. One timer per active scheduler, one-shot
 * waits of at most INT32_MAX seconds; larger requests wake at that bound for
 * owner re-evaluation. Zero wakes on the next one-second timer tick. Arm
 * replaces via delete's callback barrier, never merely disable; errors retain
 * resources for cancellation/stop retry. The shared FreeRTOS timer task needs
 * at least the official 3072-byte stack baseline. Wake callbacks must remain
 * bounded and must not perform storage I/O.
 */
hap_status_t hap_esp32_bootstrap_reminder_scheduler_create(
    const hap_esp32_reminder_scheduler_config_t *config,
    hap_reminder_scheduler_t **out_scheduler);

#ifdef __cplusplus
}
#endif
#endif
