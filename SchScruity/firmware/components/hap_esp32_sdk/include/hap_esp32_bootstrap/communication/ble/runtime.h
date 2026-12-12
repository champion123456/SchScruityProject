/* ESP32-S3/C3 片上 Bluetooth LE Runtime Factory 编译期合同。 */
#ifndef HAP_ESP32_BOOTSTRAP_COMMUNICATION_BLE_RUNTIME_H
#define HAP_ESP32_BOOTSTRAP_COMMUNICATION_BLE_RUNTIME_H

#include <stdint.h>

#include <hap/communication/ble/runtime.h>
#include <hap_bootstrap/communication/ble/runtime.h>
#include <hap/error.h>
#include <hap_extension/communication/ble/hci_transport.h>
#include <hap_extension/communication/ble/radio_bsp.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_ESP32_BLE_RUNTIME_CONFIG_VERSION UINT32_C(1)

typedef struct {
  uint32_t size;
  uint32_t version;
  const char *runtime_id;
  hap_ble_runtime_consumer_flags_t requested_consumers;
  uint32_t maximum_consumer_count;
  uint32_t controller_activity_budget;
  uint32_t acl_buffer_budget;
  uint32_t connection_budget;
  uint32_t advertising_set_budget;
  int32_t requested_transmit_power_dbm;
  uint8_t require_wifi_coexistence;
  uint8_t enable_modem_sleep;
  uint8_t reserved[2];
  hap_ble_radio_bsp_t *radio_bsp;
  hap_ble_hci_transport_t *hci_transport;
} hap_esp32_ble_runtime_config_t;

#define HAP_ESP32_BLE_RUNTIME_CONFIG_INITIALIZER(runtime_id_)                \
  {(uint32_t)sizeof(hap_esp32_ble_runtime_config_t),                         \
   HAP_ESP32_BLE_RUNTIME_CONFIG_VERSION, (runtime_id_),                     \
   HAP_BLE_RUNTIME_CONSUMER_FLAG_GENERIC_BLE, UINT32_C(1), UINT32_C(0),     \
   UINT32_C(0), UINT32_C(0), UINT32_C(0), INT32_C(0), UINT8_C(0),          \
   UINT8_C(1), {UINT8_C(0), UINT8_C(0)}, NULL, NULL}

/*
 * 片上 Controller Factory 接受可选 Radio BSP，hci_transport 必须为 NULL。
 * create 成功后 Runtime 接管 Radio BSP；失败时所有权不转移。
 * 本 Header 不依赖 Board，也不暴露 ESP-IDF 或 NimBLE 类型。
 * `esp32-ble-runtime-interface` 只保证声明存在；调用本函数还必须确认
 * SDK Feature 包含 `esp32-ble-runtime`。
 */
hap_status_t hap_esp32_bootstrap_ble_runtime_create(
    const hap_esp32_ble_runtime_config_t *config,
    hap_ble_runtime_t **out_runtime);

#ifdef __cplusplus
}
#endif

#endif
