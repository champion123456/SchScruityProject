/* Agent reminder commands — typed borrowed data, not a JSON transport API. */
#ifndef HAP_PROVIDER_REMINDER_H
#define HAP_PROVIDER_REMINDER_H
#include <hap/error.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define HAP_REMINDER_SET UINT32_C(1)
#define HAP_REMINDER_UPDATE UINT32_C(2)
#define HAP_REMINDER_DELETE UINT32_C(3)
#define HAP_REMINDER_CONTENT UINT32_C(1)
#define HAP_REMINDER_DATE UINT32_C(2)
#define HAP_REMINDER_TIME UINT32_C(4)
#define HAP_REMINDER_WEEKDAYS UINT32_C(8)
#define HAP_REMINDER_MONTHDAYS UINT32_C(16)
#define HAP_REMINDER_MONTHS UINT32_C(32)
/* Field presence bit for interval_unit and interval. */
#define HAP_REMINDER_FIELD_INTERVAL UINT32_C(64)
#define HAP_REMINDER_PICTURES UINT32_C(128)
typedef struct {
  uint32_t size, version, fields;
  const char *id;
  const char *content;
  /* ISO yyyy-MM-dd / HH:mm:ss; NULL means absent, empty means explicitly empty. */
  const char *date, *time;
  uint32_t weekdays, monthdays, months;
  /* 0 none, 1 minutely, 2 hourly, 3 daily, 4 weekly, 5 monthly, 6 yearly. */
  uint32_t interval_unit, interval;
  const char *const *picture_urls;
  uint32_t picture_count;
} hap_reminder_item_t;
typedef struct {
  uint32_t size, version, operation;
  const char *request_id;
  const hap_reminder_item_t *items;
  uint32_t count;
} hap_reminder_command_t;
/* Synchronous, ordinary Provider task. All pointers borrowed until return.
 * HAP_OK means execution completed, not merely enqueued. Return failure on
 * unsupported rules, capacity, or persistence failure. Do not reenter Provider
 * or change sink binding here. No atomicity across items is implied. */
typedef hap_status_t (*hap_reminder_handler_fn)(void *, const hap_reminder_command_t *);
#ifdef __cplusplus
}
#endif
#endif
