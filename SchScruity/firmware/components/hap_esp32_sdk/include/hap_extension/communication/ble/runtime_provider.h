/* Bluetooth LE Runtime 完整流程 Provider SPI。 */
#ifndef HAP_EXTENSION_COMMUNICATION_BLE_RUNTIME_PROVIDER_H
#define HAP_EXTENSION_COMMUNICATION_BLE_RUNTIME_PROVIDER_H

#include <stdint.h>

#include <hap/communication/ble/runtime.h>
#include <hap/error.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_BLE_RUNTIME_PROVIDER_CONFIG_VERSION UINT32_C(1)
#define HAP_BLE_RUNTIME_GRAPH_SNAPSHOT_VERSION UINT32_C(1)
#define HAP_BLE_RUNTIME_ACTIVITY_REQUEST_VERSION UINT32_C(1)
#define HAP_BLE_RUNTIME_PROVIDER_STATUS_VERSION UINT32_C(1)
#define HAP_BLE_RUNTIME_PROVIDER_OPS_VERSION UINT32_C(1)
#define HAP_BLE_RUNTIME_PROVIDER_CREATE_CONFIG_VERSION UINT32_C(1)

typedef struct hap_ble_runtime_provider hap_ble_runtime_provider_t;
typedef uint64_t hap_ble_runtime_activity_id_t;
#define HAP_BLE_RUNTIME_ACTIVITY_ID_INVALID UINT64_C(0)

typedef struct {
  uint32_t size;
  uint32_t version;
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
} hap_ble_runtime_provider_config_t;

#define HAP_BLE_RUNTIME_PROVIDER_CONFIG_INITIALIZER                          \
  {(uint32_t)sizeof(hap_ble_runtime_provider_config_t),                      \
   HAP_BLE_RUNTIME_PROVIDER_CONFIG_VERSION, UINT32_C(0), UINT32_C(0),       \
   UINT32_C(0), UINT32_C(0), UINT32_C(0), UINT32_C(0), INT32_C(0),         \
   UINT8_C(0), UINT8_C(0), {UINT8_C(0), UINT8_C(0)}}

/* Runtime Core 聚合 Consumer 后生成的不可变对象图；Provider 不保存 Registry。 */
typedef struct {
  uint32_t size;
  uint32_t version;
  uint64_t graph_revision;
  hap_ble_runtime_consumer_flags_t consumer_types;
  uint32_t consumer_count;
  uint32_t requested_controller_activity_count;
  uint32_t requested_acl_buffer_count;
  uint32_t requested_connection_count;
  uint32_t requested_advertising_set_count;
  uint32_t capability_owned_host_count;
} hap_ble_runtime_graph_snapshot_t;

#define HAP_BLE_RUNTIME_GRAPH_SNAPSHOT_INITIALIZER                           \
  {(uint32_t)sizeof(hap_ble_runtime_graph_snapshot_t),                       \
   HAP_BLE_RUNTIME_GRAPH_SNAPSHOT_VERSION, UINT64_C(0), UINT32_C(0),        \
   UINT32_C(0), UINT32_C(0), UINT32_C(0), UINT32_C(0), UINT32_C(0),        \
   UINT32_C(0)}

typedef uint32_t hap_ble_runtime_activity_kind_t;
#define HAP_BLE_RUNTIME_ACTIVITY_KIND_ADVERTISING UINT32_C(1)
#define HAP_BLE_RUNTIME_ACTIVITY_KIND_CONNECTION UINT32_C(2)
#define HAP_BLE_RUNTIME_ACTIVITY_KIND_MESH UINT32_C(3)

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_ble_runtime_activity_kind_t kind;
  uint32_t controller_activity_count;
  uint32_t acl_buffer_count;
} hap_ble_runtime_activity_request_t;

#define HAP_BLE_RUNTIME_ACTIVITY_REQUEST_INITIALIZER                         \
  {(uint32_t)sizeof(hap_ble_runtime_activity_request_t),                     \
   HAP_BLE_RUNTIME_ACTIVITY_REQUEST_VERSION, UINT32_C(0), UINT32_C(0),      \
   UINT32_C(0)}

/* Provider 不报告 Consumer Registry 或 Graph Revision；它们由 Runtime Core 拥有。 */
typedef struct {
  uint32_t size;
  uint32_t version;
  hap_ble_runtime_lifecycle_state_t lifecycle_state;
  uint32_t active_controller_activity_count;
  uint32_t allocated_acl_buffer_count;
  hap_status_t last_error;
} hap_ble_runtime_provider_status_t;

#define HAP_BLE_RUNTIME_PROVIDER_STATUS_INITIALIZER                          \
  {(uint32_t)sizeof(hap_ble_runtime_provider_status_t),                      \
   HAP_BLE_RUNTIME_PROVIDER_STATUS_VERSION,                                 \
   HAP_BLE_RUNTIME_LIFECYCLE_STATE_CREATED, UINT32_C(0), UINT32_C(0),       \
   HAP_OK}

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_status_t (*query_capabilities)(
      void *provider_context,
      hap_ble_runtime_capabilities_t *out_capabilities);
  hap_status_t (*configure)(
      void *provider_context,
      const hap_ble_runtime_provider_config_t *config);
  hap_status_t (*validate_object_graph)(
      void *provider_context,
      const hap_ble_runtime_graph_snapshot_t *snapshot);
  hap_status_t (*start)(void *provider_context);
  hap_status_t (*quiesce)(void *provider_context);
  hap_status_t (*stop)(void *provider_context);
  hap_status_t (*get_status)(
      void *provider_context,
      hap_ble_runtime_provider_status_t *out_status);
  hap_status_t (*acquire_activity)(
      void *provider_context,
      const hap_ble_runtime_activity_request_t *request,
      hap_ble_runtime_activity_id_t *out_activity_id);
  hap_status_t (*release_activity)(
      void *provider_context, hap_ble_runtime_activity_id_t activity_id);
  hap_status_t (*destroy)(void *provider_context);
} hap_ble_runtime_provider_ops_t;

#define HAP_BLE_RUNTIME_PROVIDER_OPS_INITIALIZER(                            \
    query_, configure_, validate_, start_, quiesce_, stop_, get_status_,     \
    acquire_, release_, destroy_)                                            \
  {(uint32_t)sizeof(hap_ble_runtime_provider_ops_t),                         \
   HAP_BLE_RUNTIME_PROVIDER_OPS_VERSION, (query_), (configure_), (validate_),\
   (start_), (quiesce_), (stop_), (get_status_), (acquire_), (release_),     \
   (destroy_)}

typedef struct {
  uint32_t size;
  uint32_t version;
  const hap_ble_runtime_provider_ops_t *ops;
  void *provider_context;
} hap_ble_runtime_provider_create_config_t;

#define HAP_BLE_RUNTIME_PROVIDER_CREATE_CONFIG_INITIALIZER(ops_, context_)   \
  {(uint32_t)sizeof(hap_ble_runtime_provider_create_config_t),               \
   HAP_BLE_RUNTIME_PROVIDER_CREATE_CONFIG_VERSION, (ops_), (context_)}

/* create 成功后 Provider 接管 context；失败时 context 仍归调用方。 */
hap_status_t hap_ble_runtime_provider_create(
    const hap_ble_runtime_provider_create_config_t *config,
    hap_ble_runtime_provider_t **out_provider);
/* 只允许对未被 Runtime 接管的 Provider 调用。 */
hap_status_t hap_ble_runtime_provider_destroy(
    hap_ble_runtime_provider_t *provider);

#ifdef __cplusplus
}
#endif

#endif
