/* Bluetooth LE Runtime —— Composition 创建、校验与生命周期。 */
#ifndef HAP_BOOTSTRAP_COMMUNICATION_BLE_RUNTIME_H
#define HAP_BOOTSTRAP_COMMUNICATION_BLE_RUNTIME_H

#include <stdint.h>

#include <hap/communication/ble/runtime.h>
#include <hap/error.h>
#include <hap_extension/communication/ble/hci_transport.h>
#include <hap_extension/communication/ble/radio_bsp.h>
#include <hap_extension/communication/ble/runtime_provider.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_BLE_RUNTIME_CREATE_CONFIG_VERSION UINT32_C(1)
#define HAP_BLE_RUNTIME_ID_MAX_SIZE_BYTES UINT32_C(95)

typedef struct {
  uint32_t size;
  uint32_t version;
  const char *runtime_id;
  hap_ble_runtime_provider_t *provider;
  hap_ble_runtime_provider_config_t provider_config;
  hap_ble_radio_bsp_t *radio_bsp;
  hap_ble_hci_transport_t *hci_transport;
} hap_ble_runtime_create_config_t;

#define HAP_BLE_RUNTIME_CREATE_CONFIG_INITIALIZER(runtime_id_, provider_)    \
  {(uint32_t)sizeof(hap_ble_runtime_create_config_t),                        \
   HAP_BLE_RUNTIME_CREATE_CONFIG_VERSION, (runtime_id_), (provider_),       \
   HAP_BLE_RUNTIME_PROVIDER_CONFIG_INITIALIZER, NULL, NULL}

/*
 * create 成功后 Runtime 接管 Provider 以及非 NULL 的 Radio BSP/HCI
 * Transport；失败时所有权仍归 Composition。create 不访问硬件。
 */
hap_status_t hap_bootstrap_ble_runtime_create(
    const hap_ble_runtime_create_config_t *config,
    hap_ble_runtime_t **out_runtime);

/*
 * attach/detach Consumer 后 Graph Revision 会变化。validate 对不可变对象图
 * 执行一次组合校验；start 要求 validated revision 等于 graph revision。
 * 生命周期：create -> validate -> start -> quiesce -> stop -> start/destroy。
 */
hap_status_t hap_bootstrap_ble_runtime_validate(hap_ble_runtime_t *runtime);
hap_status_t hap_bootstrap_ble_runtime_start(hap_ble_runtime_t *runtime);
hap_status_t hap_bootstrap_ble_runtime_quiesce(hap_ble_runtime_t *runtime);
hap_status_t hap_bootstrap_ble_runtime_stop(hap_ble_runtime_t *runtime);
hap_status_t hap_bootstrap_ble_runtime_destroy(hap_ble_runtime_t *runtime);

#ifdef __cplusplus
}
#endif

#endif
