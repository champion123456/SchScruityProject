/* Reminder Scheduler SPI -- one-shot wake notifications for service owners. */
#ifndef HAP_EXTENSION_REMINDER_SCHEDULER_H
#define HAP_EXTENSION_REMINDER_SCHEDULER_H

#include <hap/error.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_REMINDER_SCHEDULER_OPS_VERSION UINT32_C(1)
#define HAP_REMINDER_SCHEDULER_CONFIG_VERSION UINT32_C(1)

typedef struct hap_reminder_scheduler hap_reminder_scheduler_t;

typedef void (*hap_reminder_scheduler_wake_fn)(void *wake_context,
                                              uint64_t generation);

/* Calls are serialized by the owner. wake may run concurrently, must not call
 * service APIs, and only reports a hint. start failure must leave the provider
 * passive. cancel/stop success is a callback barrier, including queued
 * callbacks. arm_after replaces the previous one-shot wake; zero requests
 * prompt wake. On cancel/stop/destroy failure retain context and permit retry.
 */
typedef struct {
  uint32_t size;
  uint32_t version;
  hap_status_t (*start)(void *provider_context,
                        hap_reminder_scheduler_wake_fn wake,
                        void *wake_context);
  hap_status_t (*arm_after)(void *provider_context, uint32_t delay_seconds,
                            uint64_t generation);
  hap_status_t (*cancel)(void *provider_context);
  hap_status_t (*stop)(void *provider_context);
  hap_status_t (*destroy)(void *provider_context);
} hap_reminder_scheduler_ops_t;

#define HAP_REMINDER_SCHEDULER_OPS_INITIALIZER                               \
  {(uint32_t)sizeof(hap_reminder_scheduler_ops_t),                           \
   HAP_REMINDER_SCHEDULER_OPS_VERSION, NULL, NULL, NULL, NULL, NULL}

/* provider_id is copied; context ownership transfers only on create success.
 * A scheduler is exclusively borrowed by one service until service destroy. */
typedef struct {
  uint32_t size;
  uint32_t version;
  const char *provider_id;
  hap_reminder_scheduler_ops_t ops;
  void *provider_context;
} hap_reminder_scheduler_config_t;

#define HAP_REMINDER_SCHEDULER_CONFIG_INITIALIZER                            \
  {(uint32_t)sizeof(hap_reminder_scheduler_config_t),                        \
   HAP_REMINDER_SCHEDULER_CONFIG_VERSION, NULL,                              \
   HAP_REMINDER_SCHEDULER_OPS_INITIALIZER, NULL}
hap_status_t hap_reminder_scheduler_create(
    const hap_reminder_scheduler_config_t *config,
    hap_reminder_scheduler_t **out_scheduler);

/* Only passive/stopped, unborrowed objects can be destroyed. Failure preserves
 * the object, closes it permanently, and permits only another destroy call. */
hap_status_t hap_reminder_scheduler_destroy(
    hap_reminder_scheduler_t *scheduler);

#ifdef __cplusplus
}
#endif
#endif
