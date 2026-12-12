/* Generic BLE Advertising Set Product API。 */
#ifndef HAP_COMMUNICATION_BLE_ADVERTISER_H
#define HAP_COMMUNICATION_BLE_ADVERTISER_H

#include <stdint.h>

#include <hap/communication/ble/types.h>
#include <hap/error.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_BLE_ADVERTISING_DATA_VERSION UINT32_C(1)
#define HAP_BLE_ADVERTISING_SET_CONFIG_VERSION UINT32_C(1)
#define HAP_BLE_ADVERTISING_SET_STATUS_VERSION UINT32_C(1)

typedef struct {
  uint32_t size;
  uint32_t version;
  const char *device_name;
  const hap_ble_uuid_t *service_uuids;
  uint32_t service_uuid_count;
  hap_ble_byte_span_t manufacturer_data;
  hap_ble_byte_span_t service_data;
} hap_ble_advertising_data_t;

#define HAP_BLE_ADVERTISING_DATA_INITIALIZER                                 \
  {(uint32_t)sizeof(hap_ble_advertising_data_t),                             \
   HAP_BLE_ADVERTISING_DATA_VERSION, NULL, NULL, UINT32_C(0),               \
   HAP_BLE_BYTE_SPAN_INITIALIZER, HAP_BLE_BYTE_SPAN_INITIALIZER}

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_ble_advertising_set_id_t advertising_set_id;
  hap_ble_advertising_data_t advertising_data;
  hap_ble_advertising_data_t scan_response_data;
  uint32_t interval_min_us;
  uint32_t interval_max_us;
  int32_t transmit_power_dbm;
  uint8_t connectable;
  uint8_t scannable;
  uint8_t reserved[2];
} hap_ble_advertising_set_config_t;

#define HAP_BLE_ADVERTISING_SET_CONFIG_INITIALIZER                           \
  {(uint32_t)sizeof(hap_ble_advertising_set_config_t),                       \
   HAP_BLE_ADVERTISING_SET_CONFIG_VERSION,                                  \
   HAP_BLE_ADVERTISING_SET_ID_INVALID, HAP_BLE_ADVERTISING_DATA_INITIALIZER,\
   HAP_BLE_ADVERTISING_DATA_INITIALIZER, UINT32_C(0), UINT32_C(0),          \
   INT32_C(0), UINT8_C(0), UINT8_C(0), {UINT8_C(0), UINT8_C(0)}}

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_ble_advertising_set_id_t advertising_set_id;
  uint8_t started;
  uint8_t reserved[3];
  hap_status_t last_error;
} hap_ble_advertising_set_status_t;

#define HAP_BLE_ADVERTISING_SET_STATUS_INITIALIZER                           \
  {(uint32_t)sizeof(hap_ble_advertising_set_status_t),                       \
   HAP_BLE_ADVERTISING_SET_STATUS_VERSION,                                  \
   HAP_BLE_ADVERTISING_SET_ID_INVALID, UINT8_C(0),                          \
   {UINT8_C(0), UINT8_C(0), UINT8_C(0)}, HAP_OK}

/* create 返回后配置中的字符串、UUID 和 Byte Span 已被深拷贝。 */
hap_status_t hap_ble_advertiser_create_set(
    hap_ble_adapter_t *adapter,
    const hap_ble_advertising_set_config_t *config);
hap_status_t hap_ble_advertiser_start(
    hap_ble_adapter_t *adapter,
    hap_ble_advertising_set_id_t advertising_set_id);
hap_status_t hap_ble_advertiser_stop(
    hap_ble_adapter_t *adapter,
    hap_ble_advertising_set_id_t advertising_set_id);
hap_status_t hap_ble_advertiser_get_status(
    const hap_ble_adapter_t *adapter,
    hap_ble_advertising_set_id_t advertising_set_id,
    hap_ble_advertising_set_status_t *out_status);

#ifdef __cplusplus
}
#endif

#endif
