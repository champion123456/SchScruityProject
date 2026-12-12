/* Generic BLE Adapter 完整流程 Provider SPI。 */
#ifndef HAP_EXTENSION_COMMUNICATION_BLE_PROVIDER_H
#define HAP_EXTENSION_COMMUNICATION_BLE_PROVIDER_H

#include <stdint.h>

#include <hap/communication/ble/adapter.h>
#include <hap/communication/ble/advertiser.h>
#include <hap/error.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_BLE_PROVIDER_EVENT_SINK_VERSION UINT32_C(1)
#define HAP_BLE_PROVIDER_EVENT_VERSION UINT32_C(1)
#define HAP_BLE_PROVIDER_STATUS_VERSION UINT32_C(1)
#define HAP_BLE_PROVIDER_OPS_VERSION UINT32_C(1)
#define HAP_BLE_PROVIDER_CREATE_CONFIG_VERSION UINT32_C(1)

typedef struct hap_ble_provider hap_ble_provider_t;

typedef uint32_t hap_ble_provider_event_kind_t;
#define HAP_BLE_PROVIDER_EVENT_CONNECTION_OPENED UINT32_C(1)
#define HAP_BLE_PROVIDER_EVENT_CONNECTION_CLOSED UINT32_C(2)
#define HAP_BLE_PROVIDER_EVENT_CONNECTION_CHANGED UINT32_C(3)
#define HAP_BLE_PROVIDER_EVENT_GATT_READ UINT32_C(4)
#define HAP_BLE_PROVIDER_EVENT_GATT_WRITE UINT32_C(5)
#define HAP_BLE_PROVIDER_EVENT_GATT_SUBSCRIPTION_CHANGED UINT32_C(6)
#define HAP_BLE_PROVIDER_EVENT_SECURITY_CHANGED UINT32_C(7)
#define HAP_BLE_PROVIDER_EVENT_PAIRING_REQUESTED UINT32_C(8)
#define HAP_BLE_PROVIDER_EVENT_PAIRING_CANCELLED UINT32_C(9)
#define HAP_BLE_PROVIDER_EVENT_PAIRING_COMPLETED UINT32_C(10)
#define HAP_BLE_PROVIDER_EVENT_FAULT UINT32_C(11)

/* Provider 不填写 Adapter Generation；Generation 由 Event Sink 参数携带。 */
typedef struct {
  uint32_t size;
  uint32_t version;
  hap_ble_provider_event_kind_t kind;
  uint64_t occurred_at_us;
  hap_status_t status;
  union {
    hap_ble_connection_snapshot_t connection;
    hap_ble_gatt_read_event_t gatt_read;
    hap_ble_gatt_write_event_t gatt_write;
    hap_ble_gatt_subscription_event_t gatt_subscription;
    hap_ble_security_snapshot_t security;
    hap_ble_pairing_request_t pairing_request;
    hap_ble_pairing_cancellation_t pairing_cancellation;
    hap_ble_pairing_completion_t pairing_completion;
  } data;
} hap_ble_provider_event_t;

#define HAP_BLE_PROVIDER_EVENT_INITIALIZER                                   \
  {(uint32_t)sizeof(hap_ble_provider_event_t),                               \
   HAP_BLE_PROVIDER_EVENT_VERSION, UINT32_C(0), UINT64_C(0), HAP_OK,        \
   {HAP_BLE_CONNECTION_SNAPSHOT_INITIALIZER}}

/* Provider 不报告 Facade Generation；它只报告自己实际持有的资源。 */
typedef struct {
  uint32_t size;
  uint32_t version;
  hap_ble_adapter_lifecycle_state_t lifecycle_state;
  uint32_t connection_count;
  uint32_t active_advertising_set_count;
  uint32_t pending_operation_count;
  hap_status_t last_error;
} hap_ble_provider_status_t;

#define HAP_BLE_PROVIDER_STATUS_INITIALIZER                                  \
  {(uint32_t)sizeof(hap_ble_provider_status_t),                              \
   HAP_BLE_PROVIDER_STATUS_VERSION, HAP_BLE_ADAPTER_LIFECYCLE_STATE_CREATED,\
   UINT32_C(0), UINT32_C(0), UINT32_C(0), HAP_OK}

typedef hap_status_t (*hap_ble_provider_event_submit_fn)(
    void *sink_context, uint64_t generation,
    const hap_ble_provider_event_t *event);

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_ble_provider_event_submit_fn submit;
  void *sink_context;
  uint64_t generation;
} hap_ble_provider_event_sink_t;

#define HAP_BLE_PROVIDER_EVENT_SINK_INITIALIZER(submit_, context_, gen_)     \
  {(uint32_t)sizeof(hap_ble_provider_event_sink_t),                          \
   HAP_BLE_PROVIDER_EVENT_SINK_VERSION, (submit_), (context_), (gen_)}

/*
 * 所有正向操作由 Adapter 串行调用。attach_event_sink 在每轮 start 前
 * 复制新 Generation；quiesce 返回后不得再调用该 Sink。Payload 操作返回
 * HAP_OK 前必须同步消费或深拷贝数据。
 */
typedef struct {
  uint32_t size;
  uint32_t version;
  hap_status_t (*query_capabilities)(
      void *provider_context,
      hap_ble_adapter_capabilities_t *out_capabilities);
  hap_status_t (*configure)(
      void *provider_context, const hap_ble_adapter_config_t *config);
  hap_status_t (*attach_event_sink)(
      void *provider_context, const hap_ble_provider_event_sink_t *event_sink);
  hap_status_t (*start)(void *provider_context);
  hap_status_t (*activate)(void *provider_context);
  hap_status_t (*quiesce)(void *provider_context);
  hap_status_t (*stop)(void *provider_context);
  hap_status_t (*get_status)(
      void *provider_context, hap_ble_provider_status_t *out_status);
  hap_status_t (*advertising_set_create)(
      void *provider_context,
      const hap_ble_advertising_set_config_t *config);
  hap_status_t (*advertising_start)(
      void *provider_context,
      hap_ble_advertising_set_id_t advertising_set_id);
  hap_status_t (*advertising_stop)(
      void *provider_context,
      hap_ble_advertising_set_id_t advertising_set_id);
  hap_status_t (*advertising_get_status)(
      void *provider_context,
      hap_ble_advertising_set_id_t advertising_set_id,
      hap_ble_advertising_set_status_t *out_status);
  hap_status_t (*connection_get_snapshot)(
      void *provider_context, hap_ble_connection_id_t connection_id,
      hap_ble_connection_snapshot_t *out_snapshot);
  hap_status_t (*connection_update_parameters)(
      void *provider_context, hap_ble_connection_id_t connection_id,
      const hap_ble_connection_parameters_t *parameters);
  hap_status_t (*connection_disconnect)(
      void *provider_context, hap_ble_connection_id_t connection_id);
  hap_status_t (*gatt_set_value)(
      void *provider_context,
      hap_ble_characteristic_id_t characteristic_id,
      const hap_ble_byte_span_t *value);
  hap_status_t (*gatt_respond_read)(
      void *provider_context, hap_ble_connection_id_t connection_id,
      hap_ble_characteristic_id_t characteristic_id,
      const hap_ble_byte_span_t *value, hap_status_t status);
  hap_status_t (*gatt_notify)(
      void *provider_context, hap_ble_connection_id_t connection_id,
      hap_ble_characteristic_id_t characteristic_id,
      const hap_ble_byte_span_t *value);
  hap_status_t (*gatt_indicate)(
      void *provider_context, hap_ble_connection_id_t connection_id,
      hap_ble_characteristic_id_t characteristic_id,
      const hap_ble_byte_span_t *value);
  hap_status_t (*security_get_snapshot)(
      void *provider_context, hap_ble_connection_id_t connection_id,
      hap_ble_security_snapshot_t *out_snapshot);
  hap_status_t (*security_respond_pairing)(
      void *provider_context, hap_ble_connection_id_t connection_id,
      hap_ble_pairing_request_id_t request_id,
      hap_ble_pairing_decision_t decision);
  hap_status_t (*security_list_bonds)(
      void *provider_context, hap_ble_bond_summary_t *entries,
      uint32_t entry_capacity, uint32_t *out_count);
  hap_status_t (*security_forget_peer)(
      void *provider_context, const hap_ble_peer_id_t *peer_id);
  hap_status_t (*security_forget_all)(void *provider_context);
  hap_status_t (*destroy)(void *provider_context);
} hap_ble_provider_ops_t;

#define HAP_BLE_PROVIDER_OPS_INITIALIZER(                                    \
    query_, configure_, attach_, start_, activate_, quiesce_, stop_,        \
    get_status_, advertising_set_create_, advertising_start_,               \
    advertising_stop_, advertising_get_status_, connection_get_snapshot_,   \
    connection_update_parameters_, connection_disconnect_, gatt_set_value_, \
    gatt_respond_read_, gatt_notify_, gatt_indicate_,                       \
    security_get_snapshot_, security_respond_pairing_,                      \
    security_list_bonds_, security_forget_peer_, security_forget_all_,      \
    destroy_)                                                               \
  {(uint32_t)sizeof(hap_ble_provider_ops_t), HAP_BLE_PROVIDER_OPS_VERSION,  \
   (query_), (configure_), (attach_), (start_), (activate_), (quiesce_),    \
   (stop_), (get_status_), (advertising_set_create_),                       \
   (advertising_start_), (advertising_stop_), (advertising_get_status_),   \
   (connection_get_snapshot_), (connection_update_parameters_),            \
   (connection_disconnect_), (gatt_set_value_), (gatt_respond_read_),      \
   (gatt_notify_), (gatt_indicate_), (security_get_snapshot_),             \
   (security_respond_pairing_), (security_list_bonds_),                    \
   (security_forget_peer_), (security_forget_all_), (destroy_)}

typedef struct {
  uint32_t size;
  uint32_t version;
  const hap_ble_provider_ops_t *ops;
  void *provider_context;
} hap_ble_provider_create_config_t;

#define HAP_BLE_PROVIDER_CREATE_CONFIG_INITIALIZER(ops_, context_)           \
  {(uint32_t)sizeof(hap_ble_provider_create_config_t),                       \
   HAP_BLE_PROVIDER_CREATE_CONFIG_VERSION, (ops_), (context_)}

hap_status_t hap_ble_provider_create(
    const hap_ble_provider_create_config_t *config,
    hap_ble_provider_t **out_provider);
hap_status_t hap_ble_provider_destroy(hap_ble_provider_t *provider);

#ifdef __cplusplus
}
#endif

#endif
