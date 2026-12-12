/*
 * Event Bus —— 公共事件类型与操作接口定义
 *
 * 按 event_id 订阅和发布的有界队列事件总线类型。
 */
#ifndef HAP_EVENT_H
#define HAP_EVENT_H

#include <stdint.h>

#include <hap/error.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_EVENT_VERSION UINT32_C(1)
#define HAP_EVENT_SUBSCRIPTION_VERSION UINT32_C(1)

typedef struct hap_event_bus hap_event_bus_t;
typedef uint32_t hap_event_id_t;
typedef uint64_t hap_event_subscription_t;

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_event_id_t id;
  uint64_t timestamp_us;
  const void *payload;
  uint32_t payload_size;
} hap_event_t;

/* The event and its payload are borrowed and valid only during the callback. */
typedef void (*hap_event_callback_fn)(void *user_data,
                                      const hap_event_t *event);

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_event_id_t event_id;
  hap_event_callback_fn callback;
  void *user_data;
} hap_event_subscription_config_t;

hap_status_t hap_event_subscribe(
    hap_event_bus_t *bus, const hap_event_subscription_config_t *config,
    hap_event_subscription_t *out_subscription);
hap_status_t hap_event_unsubscribe(hap_event_bus_t *bus,
                                   hap_event_subscription_t subscription);
/* Copies the payload into a bounded queue; a full queue returns WOULD_BLOCK. */
hap_status_t hap_event_publish(hap_event_bus_t *bus,
                               const hap_event_t *event);

#ifdef __cplusplus
}
#endif

#endif
