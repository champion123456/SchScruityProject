/* BLE Device Identity 小型 SPI。 */
#ifndef HAP_EXTENSION_COMMUNICATION_BLE_IDENTITY_H
#define HAP_EXTENSION_COMMUNICATION_BLE_IDENTITY_H

#include <stdint.h>

#include <hap/communication/ble/types.h>
#include <hap/error.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_BLE_IDENTITY_SNAPSHOT_VERSION UINT32_C(1)
#define HAP_BLE_IDENTITY_OPS_VERSION UINT32_C(1)
#define HAP_BLE_IDENTITY_CREATE_CONFIG_VERSION UINT32_C(1)
#define HAP_BLE_DEVICE_ID_MAX_SIZE_BYTES UINT32_C(32)
#define HAP_BLE_DEVICE_NAME_MAX_SIZE_BYTES UINT32_C(63)
#define HAP_BLE_IDENTITY_MATERIAL_MAX_SIZE_BYTES UINT32_C(64)

typedef struct hap_ble_identity hap_ble_identity_t;

typedef struct {
  uint32_t size;
  uint32_t version;
  uint8_t device_id[HAP_BLE_DEVICE_ID_MAX_SIZE_BYTES];
  uint32_t device_id_size_bytes;
  char device_name[HAP_BLE_DEVICE_NAME_MAX_SIZE_BYTES + UINT32_C(1)];
  uint8_t identity_material[HAP_BLE_IDENTITY_MATERIAL_MAX_SIZE_BYTES];
  uint32_t identity_material_size_bytes;
} hap_ble_identity_snapshot_t;

#define HAP_BLE_IDENTITY_SNAPSHOT_INITIALIZER                                \
  {(uint32_t)sizeof(hap_ble_identity_snapshot_t),                            \
   HAP_BLE_IDENTITY_SNAPSHOT_VERSION, {UINT8_C(0)}, UINT32_C(0),            \
   {0}, {UINT8_C(0)}, UINT32_C(0)}

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_status_t (*read)(
      void *identity_context, hap_ble_identity_snapshot_t *out_snapshot);
  hap_status_t (*destroy)(void *identity_context);
} hap_ble_identity_ops_t;

#define HAP_BLE_IDENTITY_OPS_INITIALIZER(read_, destroy_)                    \
  {(uint32_t)sizeof(hap_ble_identity_ops_t), HAP_BLE_IDENTITY_OPS_VERSION,  \
   (read_), (destroy_)}

typedef struct {
  uint32_t size;
  uint32_t version;
  const hap_ble_identity_ops_t *ops;
  void *identity_context;
} hap_ble_identity_create_config_t;

#define HAP_BLE_IDENTITY_CREATE_CONFIG_INITIALIZER(ops_, context_)           \
  {(uint32_t)sizeof(hap_ble_identity_create_config_t),                       \
   HAP_BLE_IDENTITY_CREATE_CONFIG_VERSION, (ops_), (context_)}

hap_status_t hap_ble_identity_create(
    const hap_ble_identity_create_config_t *config,
    hap_ble_identity_t **out_identity);
hap_status_t hap_ble_identity_destroy(hap_ble_identity_t *identity);

#ifdef __cplusplus
}
#endif

#endif
