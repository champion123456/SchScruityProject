/*
 * Generic BLE Security / Bond —— Product API。
 *
 * Peer、Connection 和 Pairing Request 都使用 HAP 逻辑 ID。本文不暴露
 * Native Address、LTK/IRK/CSRK、协议栈 Bond Struct 或应用层 Host ID。
 */
#ifndef HAP_COMMUNICATION_BLE_SECURITY_H
#define HAP_COMMUNICATION_BLE_SECURITY_H

#include <stdint.h>

#include <hap/communication/ble/types.h>
#include <hap/error.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_BLE_PEER_ID_VERSION UINT32_C(1)
#define HAP_BLE_SECURITY_CONFIG_VERSION UINT32_C(1)
#define HAP_BLE_SECURITY_SNAPSHOT_VERSION UINT32_C(1)
#define HAP_BLE_PAIRING_REQUEST_VERSION UINT32_C(1)
#define HAP_BLE_PAIRING_CANCELLATION_VERSION UINT32_C(1)
#define HAP_BLE_PAIRING_COMPLETION_VERSION UINT32_C(1)
#define HAP_BLE_BOND_SUMMARY_VERSION UINT32_C(1)

#define HAP_BLE_PEER_ID_MAX_SIZE_BYTES UINT32_C(32)

typedef uint64_t hap_ble_pairing_request_id_t;
#define HAP_BLE_PAIRING_REQUEST_ID_INVALID UINT64_C(0)

typedef uint32_t hap_ble_security_level_t;
#define HAP_BLE_SECURITY_LEVEL_NONE UINT32_C(0)
#define HAP_BLE_SECURITY_LEVEL_ENCRYPTED UINT32_C(1)
#define HAP_BLE_SECURITY_LEVEL_AUTHENTICATED UINT32_C(2)
#define HAP_BLE_SECURITY_LEVEL_LE_SECURE_CONNECTIONS UINT32_C(3)

typedef uint32_t hap_ble_pairing_method_t;
#define HAP_BLE_PAIRING_METHOD_CONSENT UINT32_C(1)
#define HAP_BLE_PAIRING_METHOD_PASSKEY_DISPLAY UINT32_C(2)
#define HAP_BLE_PAIRING_METHOD_PASSKEY_INPUT UINT32_C(3)
#define HAP_BLE_PAIRING_METHOD_NUMERIC_COMPARISON UINT32_C(4)

typedef uint32_t hap_ble_pairing_decision_t;
#define HAP_BLE_PAIRING_DECISION_ACCEPT UINT32_C(1)
#define HAP_BLE_PAIRING_DECISION_REJECT UINT32_C(2)

typedef uint32_t hap_ble_peer_identity_type_t;
#define HAP_BLE_PEER_IDENTITY_TYPE_UNKNOWN UINT32_C(0)
#define HAP_BLE_PEER_IDENTITY_TYPE_PUBLIC UINT32_C(1)
#define HAP_BLE_PEER_IDENTITY_TYPE_RANDOM_STATIC UINT32_C(2)
#define HAP_BLE_PEER_IDENTITY_TYPE_RESOLVED_PRIVATE UINT32_C(3)

typedef struct {
  uint32_t size;
  uint32_t version;
  uint8_t data[HAP_BLE_PEER_ID_MAX_SIZE_BYTES];
  uint32_t data_size_bytes;
} hap_ble_peer_id_t;

#define HAP_BLE_PEER_ID_INITIALIZER                                          \
  {(uint32_t)sizeof(hap_ble_peer_id_t), HAP_BLE_PEER_ID_VERSION,            \
   {UINT8_C(0)}, UINT32_C(0)}

/* Security Policy 是 Adapter 的不可变配置；实现不得静默降级。 */
typedef struct {
  uint32_t size;
  uint32_t version;
  hap_ble_security_level_t minimum_security_level;
  uint32_t minimum_encryption_key_size_bytes;
  uint32_t maximum_bond_count;
  uint8_t require_bonding;
  uint8_t require_privacy;
  uint8_t reject_new_peer_when_bond_capacity_full;
  uint8_t reserved;
} hap_ble_security_config_t;

#define HAP_BLE_SECURITY_CONFIG_INITIALIZER                                  \
  {(uint32_t)sizeof(hap_ble_security_config_t),                              \
   HAP_BLE_SECURITY_CONFIG_VERSION, HAP_BLE_SECURITY_LEVEL_NONE,            \
   UINT32_C(16), UINT32_C(0), UINT8_C(0), UINT8_C(0), UINT8_C(1),          \
   UINT8_C(0)}

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_ble_connection_id_t connection_id;
  hap_ble_peer_id_t peer_id;
  hap_ble_security_level_t level;
  uint8_t connected;
  uint8_t encrypted;
  uint8_t authenticated;
  uint8_t secure_connections;
  uint8_t bonded;
  uint8_t reserved[3];
} hap_ble_security_snapshot_t;

#define HAP_BLE_SECURITY_SNAPSHOT_INITIALIZER                                \
  {(uint32_t)sizeof(hap_ble_security_snapshot_t),                            \
   HAP_BLE_SECURITY_SNAPSHOT_VERSION, HAP_BLE_CONNECTION_ID_INVALID,        \
   HAP_BLE_PEER_ID_INITIALIZER, HAP_BLE_SECURITY_LEVEL_NONE, UINT8_C(0),    \
   UINT8_C(0), UINT8_C(0), UINT8_C(0), UINT8_C(0),                         \
   {UINT8_C(0), UINT8_C(0), UINT8_C(0)}}

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_ble_pairing_request_id_t request_id;
  hap_ble_connection_id_t connection_id;
  hap_ble_pairing_method_t method;
  uint32_t numeric_comparison;
  uint64_t deadline_ms;
} hap_ble_pairing_request_t;

#define HAP_BLE_PAIRING_REQUEST_INITIALIZER                                  \
  {(uint32_t)sizeof(hap_ble_pairing_request_t),                              \
   HAP_BLE_PAIRING_REQUEST_VERSION, HAP_BLE_PAIRING_REQUEST_ID_INVALID,      \
   HAP_BLE_CONNECTION_ID_INVALID, UINT32_C(0), UINT32_C(0), UINT64_C(0)}

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_ble_pairing_request_id_t request_id;
  hap_ble_connection_id_t connection_id;
  hap_status_t reason;
} hap_ble_pairing_cancellation_t;

#define HAP_BLE_PAIRING_CANCELLATION_INITIALIZER                             \
  {(uint32_t)sizeof(hap_ble_pairing_cancellation_t),                         \
   HAP_BLE_PAIRING_CANCELLATION_VERSION,                                    \
   HAP_BLE_PAIRING_REQUEST_ID_INVALID, HAP_BLE_CONNECTION_ID_INVALID,       \
   HAP_ERROR_CANCELLED}

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_ble_pairing_request_id_t request_id;
  hap_ble_connection_id_t connection_id;
  hap_status_t status;
  uint8_t accepted;
  uint8_t bonded;
  uint8_t reserved[2];
} hap_ble_pairing_completion_t;

#define HAP_BLE_PAIRING_COMPLETION_INITIALIZER                               \
  {(uint32_t)sizeof(hap_ble_pairing_completion_t),                           \
   HAP_BLE_PAIRING_COMPLETION_VERSION, HAP_BLE_PAIRING_REQUEST_ID_INVALID,  \
   HAP_BLE_CONNECTION_ID_INVALID, HAP_OK, UINT8_C(0), UINT8_C(0),           \
   {UINT8_C(0), UINT8_C(0)}}

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_ble_peer_id_t peer_id;
  hap_ble_peer_identity_type_t identity_type;
  uint64_t last_used_ms;
} hap_ble_bond_summary_t;

#define HAP_BLE_BOND_SUMMARY_INITIALIZER                                     \
  {(uint32_t)sizeof(hap_ble_bond_summary_t),                                 \
   HAP_BLE_BOND_SUMMARY_VERSION, HAP_BLE_PEER_ID_INITIALIZER,               \
   HAP_BLE_PEER_IDENTITY_TYPE_UNKNOWN, UINT64_C(0)}

/*
 * 查询与操作只接受普通任务调用。Pairing 响应必须同时匹配 Connection ID、
 * Request ID 和 Deadline；重复、过期、断线后的请求返回 CANCELLED 或
 * INVALID_STATE。Forget 返回 HAP_OK 表示持久化删除已经完成。
 */
hap_status_t hap_ble_security_get_snapshot(
    const hap_ble_adapter_t *adapter, hap_ble_connection_id_t connection_id,
    hap_ble_security_snapshot_t *out_snapshot);
hap_status_t hap_ble_security_respond_pairing(
    hap_ble_adapter_t *adapter, hap_ble_connection_id_t connection_id,
    hap_ble_pairing_request_id_t request_id,
    hap_ble_pairing_decision_t decision);
hap_status_t hap_ble_security_list_bonds(
    const hap_ble_adapter_t *adapter, hap_ble_bond_summary_t *entries,
    uint32_t entry_capacity, uint32_t *out_count);
hap_status_t hap_ble_security_forget_peer(
    hap_ble_adapter_t *adapter, const hap_ble_peer_id_t *peer_id);
hap_status_t hap_ble_security_forget_all(hap_ble_adapter_t *adapter);

#ifdef __cplusplus
}
#endif

#endif
