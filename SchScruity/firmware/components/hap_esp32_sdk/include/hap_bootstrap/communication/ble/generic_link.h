/* 把 Generic BLE Adapter 的指定 GATT 通道映射为既有 hap_ble_link_t。 */
#ifndef HAP_BOOTSTRAP_COMMUNICATION_BLE_GENERIC_LINK_H
#define HAP_BOOTSTRAP_COMMUNICATION_BLE_GENERIC_LINK_H

#include <stdint.h>

#include <hap/communication/ble/adapter.h>
#include <hap/communication/ble/link.h>
#include <hap/communication/ble/security.h>
#include <hap_bootstrap/communication/ble/link.h>
#include <hap/error.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_BLE_GENERIC_LINK_CONFIG_VERSION UINT32_C(1)

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_ble_adapter_t *adapter;
  hap_ble_advertising_set_id_t advertising_set_id;
  hap_ble_service_id_t service_id;
  hap_ble_characteristic_id_t write_characteristic_id;
  hap_ble_characteristic_id_t notify_characteristic_id;
  hap_ble_security_level_t required_security_level;
  uint32_t maximum_message_size_bytes;
  uint32_t event_queue_capacity;
  uint32_t send_queue_capacity;
  uint32_t callback_task_stack_size_bytes;
} hap_ble_generic_link_config_t;

#define HAP_BLE_GENERIC_LINK_CONFIG_INITIALIZER(                             \
    adapter_, advertising_set_id_, service_id_, write_id_, notify_id_,       \
    maximum_message_size_bytes_)                                             \
  {(uint32_t)sizeof(hap_ble_generic_link_config_t),                          \
   HAP_BLE_GENERIC_LINK_CONFIG_VERSION, (adapter_), (advertising_set_id_),  \
   (service_id_), (write_id_), (notify_id_), HAP_BLE_SECURITY_LEVEL_NONE,   \
   (maximum_message_size_bytes_), HAP_BLE_LINK_DEFAULT_EVENT_QUEUE_CAPACITY,\
   HAP_BLE_LINK_DEFAULT_SEND_QUEUE_CAPACITY, UINT32_C(0)}

/*
 * Link 借用 Adapter，不拥有 Runtime、Adapter 或 GATT Database。配置引用的
 * 逻辑 ID 必须已存在。Link 只有在 Security、Subscription 与收发队列全部
 * Ready 后报告 CONNECTED；四项 Product API 与直接 Provider 路径保持不变。
 */
hap_status_t hap_bootstrap_ble_generic_link_create(
    const hap_ble_generic_link_config_t *config, hap_ble_link_t **out_link);

#ifdef __cplusplus
}
#endif

#endif
