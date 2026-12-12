/* ESP32-S3/C3 ESP-NimBLE Generic BLE Full Provider Factory 合同。 */
#ifndef HAP_ESP32_BOOTSTRAP_COMMUNICATION_BLE_NIMBLE_PROVIDER_H
#define HAP_ESP32_BOOTSTRAP_COMMUNICATION_BLE_NIMBLE_PROVIDER_H

#include <stdint.h>

#include <hap/error.h>
#include <hap_extension/communication/ble/bond_store.h>
#include <hap_extension/communication/ble/identity.h>
#include <hap_extension/communication/ble/provider.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_ESP32_NIMBLE_BLE_PROVIDER_CONFIG_VERSION UINT32_C(1)
#define HAP_ESP32_NIMBLE_BLE_PROVIDER_ID_MAX_SIZE_BYTES UINT32_C(95)
#define HAP_ESP32_NIMBLE_BLE_BOND_NAMESPACE_MAX_SIZE_BYTES UINT32_C(15)

typedef struct {
  uint32_t size;
  uint32_t version;
  const char *provider_id;
  const char *bond_namespace;
  uint32_t bond_capacity;
  hap_ble_bond_store_t *bond_store;
  hap_ble_identity_t *identity;
} hap_esp32_nimble_ble_provider_config_t;

#define HAP_ESP32_NIMBLE_BLE_PROVIDER_CONFIG_INITIALIZER(                    \
    provider_id_, bond_namespace_, bond_capacity_)                           \
  {(uint32_t)sizeof(hap_esp32_nimble_ble_provider_config_t),                 \
   HAP_ESP32_NIMBLE_BLE_PROVIDER_CONFIG_VERSION, (provider_id_),            \
   (bond_namespace_), (bond_capacity_), NULL, NULL}

/*
 * NULL Bond Store/Identity 选择 ESP32 默认 NVS Store 与 Device Identity；
 * 非 NULL 对象在成功后由 Provider 接管，失败时仍归 Composition。
 * Factory 只创建被动 Provider，不初始化 Controller/Host，也不启动广播。
 * `esp32-nimble-ble-provider-interface` 只保证配置 ABI；调用本函数还必须
 * 确认 SDK Feature 包含 `esp32-nimble-ble-provider`。
 */
hap_status_t hap_esp32_bootstrap_nimble_ble_provider_create(
    const hap_esp32_nimble_ble_provider_config_t *config,
    hap_ble_provider_t **out_provider);

#ifdef __cplusplus
}
#endif

#endif
