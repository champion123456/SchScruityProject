/* Generic BLE Adapter —— Composition 创建与生命周期。 */
#ifndef HAP_BOOTSTRAP_COMMUNICATION_BLE_ADAPTER_H
#define HAP_BOOTSTRAP_COMMUNICATION_BLE_ADAPTER_H

#include <stdint.h>

#include <hap/communication/ble/adapter.h>
#include <hap/communication/ble/runtime.h>
#include <hap/error.h>
#include <hap_extension/communication/ble/pairing_delegate.h>
#include <hap_extension/communication/ble/provider.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_BLE_ADAPTER_CREATE_CONFIG_VERSION UINT32_C(1)

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_ble_runtime_t *runtime;
  hap_ble_provider_t *provider;
  hap_ble_pairing_delegate_t *pairing_delegate;
  hap_ble_adapter_config_t adapter_config;
} hap_ble_adapter_create_config_t;

#define HAP_BLE_ADAPTER_CREATE_CONFIG_INITIALIZER(runtime_, provider_)       \
  {(uint32_t)sizeof(hap_ble_adapter_create_config_t),                        \
   HAP_BLE_ADAPTER_CREATE_CONFIG_VERSION, (runtime_), (provider_), NULL,    \
   HAP_BLE_ADAPTER_CONFIG_INITIALIZER}

/*
 * Adapter 借用 Runtime。create 成功后接管 Provider 和可选 Pairing Delegate；
 * 失败时二者仍归 Composition。create 返回前深拷贝 Adapter Config、GATT
 * Database、UUID、初始 Value 和所有有界字符串；调用方可随后释放配置内存。
 * Adapter 在 create 时作为 Generic BLE Consumer关联到 Runtime，destroy 时解除关联。
 */
hap_status_t hap_bootstrap_ble_adapter_create(
    const hap_ble_adapter_create_config_t *config,
    hap_ble_adapter_t **out_adapter);

/* Runtime 先 Start；Adapter 再 start/activate。停止顺序相反。 */
hap_status_t hap_bootstrap_ble_adapter_start(hap_ble_adapter_t *adapter);
hap_status_t hap_bootstrap_ble_adapter_activate(hap_ble_adapter_t *adapter);
hap_status_t hap_bootstrap_ble_adapter_quiesce(hap_ble_adapter_t *adapter);
hap_status_t hap_bootstrap_ble_adapter_stop(hap_ble_adapter_t *adapter);
hap_status_t hap_bootstrap_ble_adapter_destroy(hap_ble_adapter_t *adapter);

#ifdef __cplusplus
}
#endif

#endif
