/* BLE Bond Store 小型 SPI：只保存协议栈编码后的有界记录。 */
#ifndef HAP_EXTENSION_COMMUNICATION_BLE_BOND_STORE_H
#define HAP_EXTENSION_COMMUNICATION_BLE_BOND_STORE_H

#include <stdint.h>

#include <hap/communication/ble/security.h>
#include <hap/communication/ble/types.h>
#include <hap/error.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_BLE_BOND_STORE_RECORD_METADATA_VERSION UINT32_C(1)
#define HAP_BLE_BOND_STORE_OPS_VERSION UINT32_C(1)
#define HAP_BLE_BOND_STORE_CREATE_CONFIG_VERSION UINT32_C(1)

typedef struct hap_ble_bond_store hap_ble_bond_store_t;

typedef uint32_t hap_ble_bond_record_type_t;
#define HAP_BLE_BOND_RECORD_TYPE_SECURITY_KEYS UINT32_C(1)
#define HAP_BLE_BOND_RECORD_TYPE_IDENTITY_RESOLUTION UINT32_C(2)
#define HAP_BLE_BOND_RECORD_TYPE_PROTOCOL_METADATA UINT32_C(3)

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_ble_peer_id_t peer_id;
  hap_ble_bond_record_type_t record_type;
  uint32_t encoded_size_bytes;
} hap_ble_bond_store_record_metadata_t;

#define HAP_BLE_BOND_STORE_RECORD_METADATA_INITIALIZER                       \
  {(uint32_t)sizeof(hap_ble_bond_store_record_metadata_t),                   \
   HAP_BLE_BOND_STORE_RECORD_METADATA_VERSION, HAP_BLE_PEER_ID_INITIALIZER, \
   UINT32_C(0), UINT32_C(0)}

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_status_t (*start)(void *store_context);
  hap_status_t (*read)(
      void *store_context, const char *namespace_id,
      const hap_ble_peer_id_t *peer_id, hap_ble_bond_record_type_t record_type,
      uint8_t *out_data, uint32_t capacity_bytes, uint32_t *out_size_bytes);
  hap_status_t (*write_atomic)(
      void *store_context, const char *namespace_id,
      const hap_ble_peer_id_t *peer_id, hap_ble_bond_record_type_t record_type,
      const hap_ble_byte_span_t *encoded_record);
  hap_status_t (*remove_peer)(
      void *store_context, const char *namespace_id,
      const hap_ble_peer_id_t *peer_id);
  hap_status_t (*remove_all)(void *store_context, const char *namespace_id);
  hap_status_t (*list)(
      void *store_context, const char *namespace_id,
      hap_ble_bond_store_record_metadata_t *entries, uint32_t entry_capacity,
      uint32_t *out_count);
  hap_status_t (*stop)(void *store_context);
  hap_status_t (*destroy)(void *store_context);
} hap_ble_bond_store_ops_t;

#define HAP_BLE_BOND_STORE_OPS_INITIALIZER(                                  \
    start_, read_, write_, remove_peer_, remove_all_, list_, stop_,          \
    destroy_)                                                                \
  {(uint32_t)sizeof(hap_ble_bond_store_ops_t),                               \
   HAP_BLE_BOND_STORE_OPS_VERSION, (start_), (read_), (write_),              \
   (remove_peer_), (remove_all_), (list_), (stop_), (destroy_)}

typedef struct {
  uint32_t size;
  uint32_t version;
  const hap_ble_bond_store_ops_t *ops;
  void *store_context;
} hap_ble_bond_store_create_config_t;

#define HAP_BLE_BOND_STORE_CREATE_CONFIG_INITIALIZER(ops_, context_)         \
  {(uint32_t)sizeof(hap_ble_bond_store_create_config_t),                     \
   HAP_BLE_BOND_STORE_CREATE_CONFIG_VERSION, (ops_), (context_)}

hap_status_t hap_ble_bond_store_create(
    const hap_ble_bond_store_create_config_t *config,
    hap_ble_bond_store_t **out_store);
hap_status_t hap_ble_bond_store_destroy(hap_ble_bond_store_t *store);

#ifdef __cplusplus
}
#endif

#endif
