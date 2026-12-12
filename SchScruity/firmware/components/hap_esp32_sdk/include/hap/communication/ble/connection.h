/* Generic BLE 已建立连接的公共语义；不包含 Central 主动建连。 */
#ifndef HAP_COMMUNICATION_BLE_CONNECTION_H
#define HAP_COMMUNICATION_BLE_CONNECTION_H

#include <stdint.h>

#include <hap/communication/ble/types.h>
#include <hap/error.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_BLE_CONNECTION_SNAPSHOT_VERSION UINT32_C(1)
#define HAP_BLE_CONNECTION_PARAMETERS_VERSION UINT32_C(1)

typedef uint32_t hap_ble_connection_state_t;
#define HAP_BLE_CONNECTION_STATE_CONNECTED UINT32_C(1)
#define HAP_BLE_CONNECTION_STATE_DISCONNECTING UINT32_C(2)

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_ble_connection_id_t connection_id;
  hap_ble_connection_state_t state;
  hap_ble_role_flags_t local_role;
  uint32_t att_mtu;
  hap_ble_phy_t receive_phy;
  hap_ble_phy_t transmit_phy;
  uint32_t interval_us;
  uint32_t latency;
  uint32_t supervision_timeout_ms;
} hap_ble_connection_snapshot_t;

#define HAP_BLE_CONNECTION_SNAPSHOT_INITIALIZER                              \
  {(uint32_t)sizeof(hap_ble_connection_snapshot_t),                          \
   HAP_BLE_CONNECTION_SNAPSHOT_VERSION, HAP_BLE_CONNECTION_ID_INVALID,      \
   UINT32_C(0), UINT32_C(0), UINT32_C(0), HAP_BLE_PHY_UNKNOWN,              \
   HAP_BLE_PHY_UNKNOWN, UINT32_C(0), UINT32_C(0), UINT32_C(0)}

typedef struct {
  uint32_t size;
  uint32_t version;
  uint32_t interval_min_us;
  uint32_t interval_max_us;
  uint32_t latency;
  uint32_t supervision_timeout_ms;
} hap_ble_connection_parameters_t;

#define HAP_BLE_CONNECTION_PARAMETERS_INITIALIZER                            \
  {(uint32_t)sizeof(hap_ble_connection_parameters_t),                        \
   HAP_BLE_CONNECTION_PARAMETERS_VERSION, UINT32_C(0), UINT32_C(0),         \
   UINT32_C(0), UINT32_C(0)}

hap_status_t hap_ble_connection_get_snapshot(
    const hap_ble_adapter_t *adapter, hap_ble_connection_id_t connection_id,
    hap_ble_connection_snapshot_t *out_snapshot);
hap_status_t hap_ble_connection_update_parameters(
    hap_ble_adapter_t *adapter, hap_ble_connection_id_t connection_id,
    const hap_ble_connection_parameters_t *parameters);
hap_status_t hap_ble_connection_disconnect(
    hap_ble_adapter_t *adapter, hap_ble_connection_id_t connection_id);

#ifdef __cplusplus
}
#endif

#endif
