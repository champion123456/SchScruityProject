/*
 * Network Provider SPI —— Extension 层：网络连接后端实现接口
 *
 * 面向实现 Network Provider 的平台/第三方开发者，不面向 Product。
 */
#ifndef HAP_EXTENSION_NETWORK_PROVIDER_H
#define HAP_EXTENSION_NETWORK_PROVIDER_H

#include <stdint.h>

#include <hap/network.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_NETWORK_BACKEND_OPS_VERSION UINT32_C(1)
#define HAP_NETWORK_PROVIDER_CONFIG_VERSION UINT32_C(1)
#define HAP_NETWORK_PROVIDER_EVENT_VERSION UINT32_C(1)

#define HAP_NETWORK_DEFAULT_SUBSCRIBER_CAPACITY UINT32_C(8)
#define HAP_NETWORK_DEFAULT_EVENT_QUEUE_CAPACITY UINT32_C(8)
#define HAP_NETWORK_MAX_SUBSCRIBERS UINT32_C(16)

/*
 * A backend owns only platform/vendor connectivity resources. Framework owns
 * the Network handle, normalized ONLINE/OFFLINE state, subscriptions, event
 * sequence and callback executor.
 *
 * start() prepares the backend and receives a borrowed Network ingress handle.
 * activate() opens unsolicited ingress. connect()/disconnect() perform the
 * requested physical transition; Framework commits and publishes successful
 * requested transitions. quiesce() is a barrier against further ingress,
 * stop() releases running resources, and destroy() releases backend context.
 */
typedef hap_status_t (*hap_network_backend_start_fn)(
    void *context, hap_network_t *network);
typedef hap_status_t (*hap_network_backend_lifecycle_fn)(void *context);
typedef hap_status_t (*hap_network_backend_transition_fn)(
    void *context, uint32_t timeout_ms);

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_network_backend_start_fn start;
  hap_network_backend_lifecycle_fn activate;
  hap_network_backend_transition_fn connect;
  hap_network_backend_transition_fn disconnect;
  hap_network_backend_lifecycle_fn quiesce;
  hap_network_backend_lifecycle_fn stop;
  hap_network_backend_lifecycle_fn destroy;
} hap_network_backend_ops_t;

typedef struct {
  uint32_t size;
  uint32_t version;
  const hap_network_backend_ops_t *backend_ops;
  void *backend_context;
  uint32_t subscriber_capacity;
  uint32_t event_queue_capacity;
  /* 0 selects the verified Platform default, which must sustain the
   * callback dispatch chain, never a create-only minimal stack. */
  uint32_t callback_task_stack_size_bytes;
} hap_network_provider_config_t;

/* subscriber_capacity is in [1, HAP_NETWORK_MAX_SUBSCRIBERS]. Event work
 * carries a fixed bounded subscription snapshot and allocates no payload heap. */

#define HAP_NETWORK_PROVIDER_CONFIG_INITIALIZER(backend_ops_, context_)      \
  {                                                                          \
    sizeof(hap_network_provider_config_t),                                    \
        HAP_NETWORK_PROVIDER_CONFIG_VERSION, (backend_ops_), (context_),      \
        HAP_NETWORK_DEFAULT_SUBSCRIBER_CAPACITY,                              \
        HAP_NETWORK_DEFAULT_EVENT_QUEUE_CAPACITY, UINT32_C(0)                 \
  }

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_network_state_t state;
  hap_status_t status;
} hap_network_provider_event_t;

/*
 * On success Framework owns backend_context until backend destroy completes.
 * On failure ownership remains with the caller.
 */
hap_status_t hap_network_provider_create(
    const hap_network_provider_config_t *config,
    hap_network_t **out_network);

/*
 * Submits an unsolicited physical transition after activate and before
 * quiesce returns. Requested connect/disconnect completion is returned through
 * the corresponding backend operation and must not also be submitted here.
 * A physical link change racing a requested operation is retained and applied
 * after that operation completes. The event is copied before return. This API
 * is ordinary-task safe, not ISR-safe.
 */
hap_status_t hap_network_provider_ingress_event(
    hap_network_t *network, const hap_network_provider_event_t *event);

#ifdef __cplusplus
}
#endif

#endif
