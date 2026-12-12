/* 标准 HCI Command/Event/ACL Packet 传输小型 SPI。 */
#ifndef HAP_EXTENSION_COMMUNICATION_BLE_HCI_TRANSPORT_H
#define HAP_EXTENSION_COMMUNICATION_BLE_HCI_TRANSPORT_H

#include <stdint.h>

#include <hap/communication/ble/types.h>
#include <hap/error.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_BLE_HCI_TRANSPORT_RX_SINK_VERSION UINT32_C(1)
#define HAP_BLE_HCI_TRANSPORT_OPS_VERSION UINT32_C(1)
#define HAP_BLE_HCI_TRANSPORT_CREATE_CONFIG_VERSION UINT32_C(1)

typedef struct hap_ble_hci_transport hap_ble_hci_transport_t;

typedef uint32_t hap_ble_hci_packet_type_t;
#define HAP_BLE_HCI_PACKET_TYPE_COMMAND UINT32_C(1)
#define HAP_BLE_HCI_PACKET_TYPE_EVENT UINT32_C(2)
#define HAP_BLE_HCI_PACKET_TYPE_ACL UINT32_C(3)

typedef hap_status_t (*hap_ble_hci_transport_receive_fn)(
    void *sink_context, hap_ble_hci_packet_type_t packet_type,
    const hap_ble_byte_span_t *packet);

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_ble_hci_transport_receive_fn receive;
  void *sink_context;
} hap_ble_hci_transport_rx_sink_t;

#define HAP_BLE_HCI_TRANSPORT_RX_SINK_INITIALIZER(receive_, context_)        \
  {(uint32_t)sizeof(hap_ble_hci_transport_rx_sink_t),                        \
   HAP_BLE_HCI_TRANSPORT_RX_SINK_VERSION, (receive_), (context_)}

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_status_t (*attach_rx_sink)(
      void *transport_context,
      const hap_ble_hci_transport_rx_sink_t *rx_sink);
  hap_status_t (*start)(void *transport_context);
  hap_status_t (*send)(
      void *transport_context, hap_ble_hci_packet_type_t packet_type,
      const hap_ble_byte_span_t *packet);
  hap_status_t (*quiesce)(void *transport_context);
  hap_status_t (*stop)(void *transport_context);
  hap_status_t (*destroy)(void *transport_context);
} hap_ble_hci_transport_ops_t;

#define HAP_BLE_HCI_TRANSPORT_OPS_INITIALIZER(                               \
    attach_, start_, send_, quiesce_, stop_, destroy_)                       \
  {(uint32_t)sizeof(hap_ble_hci_transport_ops_t),                            \
   HAP_BLE_HCI_TRANSPORT_OPS_VERSION, (attach_), (start_), (send_),          \
   (quiesce_), (stop_), (destroy_)}

typedef struct {
  uint32_t size;
  uint32_t version;
  const hap_ble_hci_transport_ops_t *ops;
  void *transport_context;
} hap_ble_hci_transport_create_config_t;

#define HAP_BLE_HCI_TRANSPORT_CREATE_CONFIG_INITIALIZER(ops_, context_)      \
  {(uint32_t)sizeof(hap_ble_hci_transport_create_config_t),                  \
   HAP_BLE_HCI_TRANSPORT_CREATE_CONFIG_VERSION, (ops_), (context_)}

hap_status_t hap_ble_hci_transport_create(
    const hap_ble_hci_transport_create_config_t *config,
    hap_ble_hci_transport_t **out_transport);
hap_status_t hap_ble_hci_transport_destroy(
    hap_ble_hci_transport_t *transport);

#ifdef __cplusplus
}
#endif

#endif
