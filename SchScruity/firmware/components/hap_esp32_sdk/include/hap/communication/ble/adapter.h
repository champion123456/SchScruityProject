/*
 * Generic BLE Adapter —— Product 根对象与统一事件入口。
 *
 * 基础纵切只发布 Broadcaster、Peripheral、已建立 Connection、静态 GATT
 * Server 与 Security/Bond；不包含 Scanner、Central、GATT Client 或 L2CAP CoC。
 */
#ifndef HAP_COMMUNICATION_BLE_ADAPTER_H
#define HAP_COMMUNICATION_BLE_ADAPTER_H

#include <stdint.h>

#include <hap/communication/ble/connection.h>
#include <hap/communication/ble/gatt_server.h>
#include <hap/communication/ble/security.h>
#include <hap/communication/ble/types.h>
#include <hap/error.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_BLE_ADAPTER_CONFIG_VERSION UINT32_C(1)
#define HAP_BLE_ADAPTER_CAPABILITIES_VERSION UINT32_C(1)
#define HAP_BLE_ADAPTER_STATUS_VERSION UINT32_C(1)
#define HAP_BLE_ADAPTER_EVENT_VERSION UINT32_C(1)
#define HAP_BLE_ADAPTER_HANDLER_CONFIG_VERSION UINT32_C(1)

typedef uint32_t hap_ble_adapter_lifecycle_state_t;
#define HAP_BLE_ADAPTER_LIFECYCLE_STATE_CREATED UINT32_C(1)
#define HAP_BLE_ADAPTER_LIFECYCLE_STATE_STARTED UINT32_C(2)
#define HAP_BLE_ADAPTER_LIFECYCLE_STATE_ACTIVE UINT32_C(3)
#define HAP_BLE_ADAPTER_LIFECYCLE_STATE_QUIESCING UINT32_C(4)
#define HAP_BLE_ADAPTER_LIFECYCLE_STATE_STOPPED UINT32_C(5)
#define HAP_BLE_ADAPTER_LIFECYCLE_STATE_FAULT UINT32_C(6)

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_ble_adapter_id_t adapter_id;
  hap_ble_role_flags_t roles;
  uint32_t maximum_advertising_set_count;
  uint32_t maximum_connection_count;
  uint32_t preferred_att_mtu;
  hap_ble_gatt_database_t gatt_database;
  hap_ble_security_config_t security;
  uint32_t event_queue_capacity;
  uint32_t operation_queue_capacity;
  uint32_t notification_queue_capacity;
  uint32_t indication_queue_capacity;
  uint32_t write_queue_capacity;
  uint32_t callback_task_stack_size_bytes;
  uint32_t requested_runtime_activity_count;
  uint32_t requested_runtime_acl_buffer_count;
} hap_ble_adapter_config_t;

#define HAP_BLE_ADAPTER_CONFIG_INITIALIZER                                   \
  {(uint32_t)sizeof(hap_ble_adapter_config_t),                               \
   HAP_BLE_ADAPTER_CONFIG_VERSION, HAP_BLE_ADAPTER_ID_INVALID,              \
   UINT32_C(0), UINT32_C(0), UINT32_C(0), UINT32_C(23),                    \
   HAP_BLE_GATT_DATABASE_INITIALIZER, HAP_BLE_SECURITY_CONFIG_INITIALIZER,  \
   UINT32_C(8), UINT32_C(8), UINT32_C(8), UINT32_C(4), UINT32_C(8),        \
   UINT32_C(0), UINT32_C(0), UINT32_C(0)}

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_ble_role_flags_t supported_roles;
  uint32_t maximum_advertising_set_count;
  uint32_t maximum_connection_count;
  uint32_t maximum_gatt_service_count;
  uint32_t maximum_gatt_characteristic_count;
  uint32_t maximum_att_mtu;
  uint32_t maximum_bond_count;
  hap_ble_security_level_t maximum_security_level;
  uint32_t maximum_encryption_key_size_bytes;
  uint32_t supported_phy_flags;
  uint8_t supports_notify;
  uint8_t supports_indicate;
  uint8_t supports_privacy;
  uint8_t supports_restart;
} hap_ble_adapter_capabilities_t;

#define HAP_BLE_ADAPTER_CAPABILITIES_INITIALIZER                             \
  {(uint32_t)sizeof(hap_ble_adapter_capabilities_t),                         \
   HAP_BLE_ADAPTER_CAPABILITIES_VERSION, UINT32_C(0), UINT32_C(0),          \
   UINT32_C(0), UINT32_C(0), UINT32_C(0), UINT32_C(0), UINT32_C(0),        \
   HAP_BLE_SECURITY_LEVEL_NONE, UINT32_C(0), UINT32_C(0), UINT8_C(0),       \
   UINT8_C(0),                                                              \
   UINT8_C(0), UINT8_C(0)}

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_ble_adapter_lifecycle_state_t lifecycle_state;
  uint64_t generation;
  uint32_t connection_count;
  uint32_t active_advertising_set_count;
  uint32_t pending_operation_count;
  hap_status_t last_error;
} hap_ble_adapter_status_t;

#define HAP_BLE_ADAPTER_STATUS_INITIALIZER                                   \
  {(uint32_t)sizeof(hap_ble_adapter_status_t),                               \
   HAP_BLE_ADAPTER_STATUS_VERSION, HAP_BLE_ADAPTER_LIFECYCLE_STATE_CREATED, \
   UINT64_C(0), UINT32_C(0), UINT32_C(0), UINT32_C(0), HAP_OK}

typedef uint32_t hap_ble_adapter_event_kind_t;
#define HAP_BLE_ADAPTER_EVENT_CONNECTION_OPENED UINT32_C(1)
#define HAP_BLE_ADAPTER_EVENT_CONNECTION_CLOSED UINT32_C(2)
#define HAP_BLE_ADAPTER_EVENT_CONNECTION_CHANGED UINT32_C(3)
#define HAP_BLE_ADAPTER_EVENT_GATT_READ UINT32_C(4)
#define HAP_BLE_ADAPTER_EVENT_GATT_WRITE UINT32_C(5)
#define HAP_BLE_ADAPTER_EVENT_GATT_SUBSCRIPTION_CHANGED UINT32_C(6)
#define HAP_BLE_ADAPTER_EVENT_SECURITY_CHANGED UINT32_C(7)
#define HAP_BLE_ADAPTER_EVENT_FAULT UINT32_C(8)

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_ble_adapter_event_kind_t kind;
  uint64_t generation;
  uint64_t occurred_at_us;
  hap_status_t status;
  union {
    hap_ble_connection_snapshot_t connection;
    hap_ble_gatt_read_event_t gatt_read;
    hap_ble_gatt_write_event_t gatt_write;
    hap_ble_gatt_subscription_event_t gatt_subscription;
    hap_ble_security_snapshot_t security;
  } data;
} hap_ble_adapter_event_t;

#define HAP_BLE_ADAPTER_EVENT_INITIALIZER                                    \
  {(uint32_t)sizeof(hap_ble_adapter_event_t),                                \
   HAP_BLE_ADAPTER_EVENT_VERSION, UINT32_C(0), UINT64_C(0), UINT64_C(0),    \
   HAP_OK, {HAP_BLE_CONNECTION_SNAPSHOT_INITIALIZER}}

/* Event 和其中 Byte Span 只借用到 Handler 返回；Handler FIFO 串行执行。 */
typedef void (*hap_ble_adapter_handler_fn)(
    void *user_data, const hap_ble_adapter_event_t *event);

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_ble_adapter_handler_fn handler;
  void *user_data;
} hap_ble_adapter_handler_config_t;

#define HAP_BLE_ADAPTER_HANDLER_CONFIG_INITIALIZER(handler_, user_data_)     \
  {(uint32_t)sizeof(hap_ble_adapter_handler_config_t),                       \
   HAP_BLE_ADAPTER_HANDLER_CONFIG_VERSION, (handler_), (user_data_)}

hap_status_t hap_ble_adapter_get_capabilities(
    const hap_ble_adapter_t *adapter,
    hap_ble_adapter_capabilities_t *out_capabilities);
hap_status_t hap_ble_adapter_get_status(
    const hap_ble_adapter_t *adapter, hap_ble_adapter_status_t *out_status);
hap_status_t hap_ble_adapter_set_handler(
    hap_ble_adapter_t *adapter,
    const hap_ble_adapter_handler_config_t *config);
hap_status_t hap_ble_adapter_clear_handler(hap_ble_adapter_t *adapter);

#ifdef __cplusplus
}
#endif

#endif
