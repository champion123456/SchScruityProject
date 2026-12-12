/*
 * Bluetooth LE Runtime —— Product 只读查询面。
 *
 * Runtime 是一个物理 BLE 实例的唯一 Controller、Host、HCI 与 Radio
 * Owner。Product 只能查询稳定能力和状态；创建、校验和生命周期由
 * Composition 通过 hap_bootstrap/communication/ble/runtime.h 驱动。
 */
#ifndef HAP_COMMUNICATION_BLE_RUNTIME_H
#define HAP_COMMUNICATION_BLE_RUNTIME_H

#include <stdint.h>

#include <hap/communication/ble/types.h>
#include <hap/error.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_BLE_RUNTIME_CAPABILITIES_VERSION UINT32_C(1)
#define HAP_BLE_RUNTIME_STATUS_VERSION UINT32_C(1)

typedef uint32_t hap_ble_runtime_lifecycle_state_t;
#define HAP_BLE_RUNTIME_LIFECYCLE_STATE_CREATED UINT32_C(1)
#define HAP_BLE_RUNTIME_LIFECYCLE_STATE_STARTED UINT32_C(2)
#define HAP_BLE_RUNTIME_LIFECYCLE_STATE_QUIESCING UINT32_C(3)
#define HAP_BLE_RUNTIME_LIFECYCLE_STATE_STOPPED UINT32_C(4)
#define HAP_BLE_RUNTIME_LIFECYCLE_STATE_FAULT UINT32_C(5)

typedef uint32_t hap_ble_controller_kind_t;
#define HAP_BLE_CONTROLLER_KIND_ON_CHIP UINT32_C(1)
#define HAP_BLE_CONTROLLER_KIND_EXTERNAL_HCI UINT32_C(2)
#define HAP_BLE_CONTROLLER_KIND_IMPLEMENTATION_OWNED UINT32_C(3)

typedef uint32_t hap_ble_host_mode_t;
#define HAP_BLE_HOST_MODE_RUNTIME_MANAGED UINT32_C(1)
#define HAP_BLE_HOST_MODE_CAPABILITY_OWNED UINT32_C(2)
#define HAP_BLE_HOST_MODE_IMPLEMENTATION_OWNED UINT32_C(3)

typedef uint32_t hap_ble_runtime_consumer_flags_t;
#define HAP_BLE_RUNTIME_CONSUMER_FLAG_GENERIC_BLE (UINT32_C(1) << 0)
#define HAP_BLE_RUNTIME_CONSUMER_FLAG_MESH (UINT32_C(1) << 1)

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_ble_controller_kind_t controller_kind;
  hap_ble_host_mode_t host_mode;
  hap_ble_runtime_consumer_flags_t supported_consumers;
  uint32_t maximum_consumer_count;
  uint32_t maximum_controller_activity_count;
  uint32_t maximum_acl_buffer_count;
  uint32_t maximum_connection_count;
  uint32_t maximum_advertising_set_count;
  uint8_t supports_wifi_coexistence;
  uint8_t supports_modem_sleep;
  uint8_t supports_restart;
  uint8_t reserved;
} hap_ble_runtime_capabilities_t;

#define HAP_BLE_RUNTIME_CAPABILITIES_INITIALIZER                             \
  {(uint32_t)sizeof(hap_ble_runtime_capabilities_t),                         \
   HAP_BLE_RUNTIME_CAPABILITIES_VERSION, UINT32_C(0), UINT32_C(0),          \
   UINT32_C(0), UINT32_C(0), UINT32_C(0), UINT32_C(0), UINT32_C(0),        \
   UINT32_C(0), UINT8_C(0), UINT8_C(0), UINT8_C(0), UINT8_C(0)}

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_ble_runtime_lifecycle_state_t lifecycle_state;
  uint64_t graph_revision;
  uint64_t validated_graph_revision;
  uint32_t attached_consumer_count;
  uint32_t active_consumer_count;
  uint32_t active_controller_activity_count;
  uint32_t allocated_acl_buffer_count;
  hap_status_t last_error;
} hap_ble_runtime_status_t;

#define HAP_BLE_RUNTIME_STATUS_INITIALIZER                                   \
  {(uint32_t)sizeof(hap_ble_runtime_status_t),                               \
   HAP_BLE_RUNTIME_STATUS_VERSION,                                           \
   HAP_BLE_RUNTIME_LIFECYCLE_STATE_CREATED, UINT64_C(0), UINT64_C(0),       \
   UINT32_C(0), UINT32_C(0), UINT32_C(0), UINT32_C(0), HAP_OK}

/* 输出结构必须使用对应 INITIALIZER 初始化；函数可从普通任务调用。 */
hap_status_t hap_ble_runtime_get_capabilities(
    const hap_ble_runtime_t *runtime,
    hap_ble_runtime_capabilities_t *out_capabilities);
hap_status_t hap_ble_runtime_get_status(
    const hap_ble_runtime_t *runtime, hap_ble_runtime_status_t *out_status);

#ifdef __cplusplus
}
#endif

#endif
