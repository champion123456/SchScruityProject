/* Pairing Delegate 小型 SPI：把需要用户决定的配对事件交给 Product。 */
#ifndef HAP_EXTENSION_COMMUNICATION_BLE_PAIRING_DELEGATE_H
#define HAP_EXTENSION_COMMUNICATION_BLE_PAIRING_DELEGATE_H

#include <stdint.h>

#include <hap/communication/ble/security.h>
#include <hap/error.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_BLE_PAIRING_DELEGATE_OPS_VERSION UINT32_C(1)
#define HAP_BLE_PAIRING_DELEGATE_CREATE_CONFIG_VERSION UINT32_C(1)

typedef struct hap_ble_pairing_delegate hap_ble_pairing_delegate_t;

typedef uint32_t hap_ble_pairing_delegate_disposition_t;
#define HAP_BLE_PAIRING_DELEGATE_DISPOSITION_REJECT UINT32_C(1)
#define HAP_BLE_PAIRING_DELEGATE_DISPOSITION_PENDING UINT32_C(2)

/*
 * requested 返回 PENDING 后，Product 只能通过
 * hap_ble_security_respond_pairing() 完成该请求；返回 REJECT 表示同步拒绝。
 * cancelled/completed 与 requested 在同一有界执行上下文中 FIFO 串行调用。
 */
typedef struct {
  uint32_t size;
  uint32_t version;
  hap_status_t (*requested)(
      void *delegate_context, const hap_ble_pairing_request_t *request,
      hap_ble_pairing_delegate_disposition_t *out_disposition);
  void (*cancelled)(
      void *delegate_context,
      const hap_ble_pairing_cancellation_t *cancellation);
  void (*completed)(
      void *delegate_context, const hap_ble_pairing_completion_t *completion);
  hap_status_t (*destroy)(void *delegate_context);
} hap_ble_pairing_delegate_ops_t;

#define HAP_BLE_PAIRING_DELEGATE_OPS_INITIALIZER(                            \
    requested_, cancelled_, completed_, destroy_)                            \
  {(uint32_t)sizeof(hap_ble_pairing_delegate_ops_t),                         \
   HAP_BLE_PAIRING_DELEGATE_OPS_VERSION, (requested_), (cancelled_),        \
   (completed_), (destroy_)}

typedef struct {
  uint32_t size;
  uint32_t version;
  const hap_ble_pairing_delegate_ops_t *ops;
  void *delegate_context;
} hap_ble_pairing_delegate_create_config_t;

#define HAP_BLE_PAIRING_DELEGATE_CREATE_CONFIG_INITIALIZER(ops_, context_)   \
  {(uint32_t)sizeof(hap_ble_pairing_delegate_create_config_t),               \
   HAP_BLE_PAIRING_DELEGATE_CREATE_CONFIG_VERSION, (ops_), (context_)}

hap_status_t hap_ble_pairing_delegate_create(
    const hap_ble_pairing_delegate_create_config_t *config,
    hap_ble_pairing_delegate_t **out_delegate);
hap_status_t hap_ble_pairing_delegate_destroy(
    hap_ble_pairing_delegate_t *delegate);

#ifdef __cplusplus
}
#endif

#endif
