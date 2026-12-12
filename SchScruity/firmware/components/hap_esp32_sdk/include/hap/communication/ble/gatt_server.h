/* Generic BLE 静态 GATT Server Database 与运行时操作。 */
#ifndef HAP_COMMUNICATION_BLE_GATT_SERVER_H
#define HAP_COMMUNICATION_BLE_GATT_SERVER_H

#include <stdint.h>

#include <hap/communication/ble/security.h>
#include <hap/communication/ble/types.h>
#include <hap/error.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_BLE_GATT_CHARACTERISTIC_CONFIG_VERSION UINT32_C(1)
#define HAP_BLE_GATT_SERVICE_CONFIG_VERSION UINT32_C(1)
#define HAP_BLE_GATT_DATABASE_VERSION UINT32_C(1)
#define HAP_BLE_GATT_READ_EVENT_VERSION UINT32_C(1)
#define HAP_BLE_GATT_WRITE_EVENT_VERSION UINT32_C(1)
#define HAP_BLE_GATT_SUBSCRIPTION_EVENT_VERSION UINT32_C(1)

typedef uint32_t hap_ble_gatt_characteristic_properties_t;
#define HAP_BLE_GATT_CHARACTERISTIC_PROPERTY_READ (UINT32_C(1) << 0)
#define HAP_BLE_GATT_CHARACTERISTIC_PROPERTY_WRITE (UINT32_C(1) << 1)
#define HAP_BLE_GATT_CHARACTERISTIC_PROPERTY_WRITE_WITHOUT_RESPONSE          \
  (UINT32_C(1) << 2)
#define HAP_BLE_GATT_CHARACTERISTIC_PROPERTY_NOTIFY (UINT32_C(1) << 3)
#define HAP_BLE_GATT_CHARACTERISTIC_PROPERTY_INDICATE (UINT32_C(1) << 4)

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_ble_characteristic_id_t characteristic_id;
  hap_ble_uuid_t uuid;
  hap_ble_gatt_characteristic_properties_t properties;
  hap_ble_security_level_t minimum_read_security_level;
  hap_ble_security_level_t minimum_write_security_level;
  uint32_t maximum_value_size_bytes;
  hap_ble_byte_span_t initial_value;
} hap_ble_gatt_characteristic_config_t;

#define HAP_BLE_GATT_CHARACTERISTIC_CONFIG_INITIALIZER                       \
  {(uint32_t)sizeof(hap_ble_gatt_characteristic_config_t),                   \
   HAP_BLE_GATT_CHARACTERISTIC_CONFIG_VERSION,                              \
   HAP_BLE_CHARACTERISTIC_ID_INVALID, HAP_BLE_UUID_INITIALIZER,             \
   UINT32_C(0), HAP_BLE_SECURITY_LEVEL_NONE, HAP_BLE_SECURITY_LEVEL_NONE,   \
   UINT32_C(0), HAP_BLE_BYTE_SPAN_INITIALIZER}

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_ble_service_id_t service_id;
  hap_ble_uuid_t uuid;
  const hap_ble_gatt_characteristic_config_t *characteristics;
  uint32_t characteristic_count;
  uint8_t primary;
  uint8_t reserved[3];
} hap_ble_gatt_service_config_t;

#define HAP_BLE_GATT_SERVICE_CONFIG_INITIALIZER                              \
  {(uint32_t)sizeof(hap_ble_gatt_service_config_t),                          \
   HAP_BLE_GATT_SERVICE_CONFIG_VERSION, HAP_BLE_SERVICE_ID_INVALID,         \
   HAP_BLE_UUID_INITIALIZER, NULL, UINT32_C(0), UINT8_C(1),                 \
   {UINT8_C(0), UINT8_C(0), UINT8_C(0)}}

typedef struct {
  uint32_t size;
  uint32_t version;
  const hap_ble_gatt_service_config_t *services;
  uint32_t service_count;
} hap_ble_gatt_database_t;

#define HAP_BLE_GATT_DATABASE_INITIALIZER                                    \
  {(uint32_t)sizeof(hap_ble_gatt_database_t),                               \
   HAP_BLE_GATT_DATABASE_VERSION, NULL, UINT32_C(0)}

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_ble_connection_id_t connection_id;
  hap_ble_characteristic_id_t characteristic_id;
  uint32_t offset;
  uint32_t maximum_value_size_bytes;
} hap_ble_gatt_read_event_t;

#define HAP_BLE_GATT_READ_EVENT_INITIALIZER                                  \
  {(uint32_t)sizeof(hap_ble_gatt_read_event_t),                              \
   HAP_BLE_GATT_READ_EVENT_VERSION, HAP_BLE_CONNECTION_ID_INVALID,          \
   HAP_BLE_CHARACTERISTIC_ID_INVALID, UINT32_C(0), UINT32_C(0)}

/* Event 中的 value 仅借用到 Adapter Handler 返回。 */
typedef struct {
  uint32_t size;
  uint32_t version;
  hap_ble_connection_id_t connection_id;
  hap_ble_characteristic_id_t characteristic_id;
  hap_ble_byte_span_t value;
  uint8_t response_required;
  uint8_t reserved[3];
} hap_ble_gatt_write_event_t;

#define HAP_BLE_GATT_WRITE_EVENT_INITIALIZER                                 \
  {(uint32_t)sizeof(hap_ble_gatt_write_event_t),                             \
   HAP_BLE_GATT_WRITE_EVENT_VERSION, HAP_BLE_CONNECTION_ID_INVALID,         \
   HAP_BLE_CHARACTERISTIC_ID_INVALID, HAP_BLE_BYTE_SPAN_INITIALIZER,        \
   UINT8_C(0), {UINT8_C(0), UINT8_C(0), UINT8_C(0)}}

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_ble_connection_id_t connection_id;
  hap_ble_characteristic_id_t characteristic_id;
  uint8_t notifications_enabled;
  uint8_t indications_enabled;
  uint8_t reserved[2];
} hap_ble_gatt_subscription_event_t;

#define HAP_BLE_GATT_SUBSCRIPTION_EVENT_INITIALIZER                          \
  {(uint32_t)sizeof(hap_ble_gatt_subscription_event_t),                      \
   HAP_BLE_GATT_SUBSCRIPTION_EVENT_VERSION,                                 \
   HAP_BLE_CONNECTION_ID_INVALID, HAP_BLE_CHARACTERISTIC_ID_INVALID,        \
   UINT8_C(0), UINT8_C(0), {UINT8_C(0), UINT8_C(0)}}

/* HAP_OK 表示 Payload 已同步消费或深拷贝；不表示对端已经收到。 */
hap_status_t hap_ble_gatt_server_set_value(
    hap_ble_adapter_t *adapter,
    hap_ble_characteristic_id_t characteristic_id,
    const hap_ble_byte_span_t *value);
hap_status_t hap_ble_gatt_server_respond_read(
    hap_ble_adapter_t *adapter, hap_ble_connection_id_t connection_id,
    hap_ble_characteristic_id_t characteristic_id,
    const hap_ble_byte_span_t *value, hap_status_t status);
hap_status_t hap_ble_gatt_server_notify(
    hap_ble_adapter_t *adapter, hap_ble_connection_id_t connection_id,
    hap_ble_characteristic_id_t characteristic_id,
    const hap_ble_byte_span_t *value);
hap_status_t hap_ble_gatt_server_indicate(
    hap_ble_adapter_t *adapter, hap_ble_connection_id_t connection_id,
    hap_ble_characteristic_id_t characteristic_id,
    const hap_ble_byte_span_t *value);

#ifdef __cplusplus
}
#endif

#endif
