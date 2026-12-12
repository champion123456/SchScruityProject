/* BLE Radio Board Support 小型 SPI。 */
#ifndef HAP_EXTENSION_COMMUNICATION_BLE_RADIO_BSP_H
#define HAP_EXTENSION_COMMUNICATION_BLE_RADIO_BSP_H

#include <stdint.h>

#include <hap/error.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_BLE_RADIO_BSP_OPS_VERSION UINT32_C(1)
#define HAP_BLE_RADIO_BSP_CREATE_CONFIG_VERSION UINT32_C(1)

typedef struct hap_ble_radio_bsp hap_ble_radio_bsp_t;

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_status_t (*prepare)(void *bsp_context);
  hap_status_t (*set_enabled)(void *bsp_context, uint8_t enabled);
  hap_status_t (*unprepare)(void *bsp_context);
  hap_status_t (*destroy)(void *bsp_context);
} hap_ble_radio_bsp_ops_t;

#define HAP_BLE_RADIO_BSP_OPS_INITIALIZER(                                   \
    prepare_, set_enabled_, unprepare_, destroy_)                            \
  {(uint32_t)sizeof(hap_ble_radio_bsp_ops_t), HAP_BLE_RADIO_BSP_OPS_VERSION,\
   (prepare_), (set_enabled_), (unprepare_), (destroy_)}

typedef struct {
  uint32_t size;
  uint32_t version;
  const hap_ble_radio_bsp_ops_t *ops;
  void *bsp_context;
} hap_ble_radio_bsp_create_config_t;

#define HAP_BLE_RADIO_BSP_CREATE_CONFIG_INITIALIZER(ops_, context_)          \
  {(uint32_t)sizeof(hap_ble_radio_bsp_create_config_t),                      \
   HAP_BLE_RADIO_BSP_CREATE_CONFIG_VERSION, (ops_), (context_)}

hap_status_t hap_ble_radio_bsp_create(
    const hap_ble_radio_bsp_create_config_t *config,
    hap_ble_radio_bsp_t **out_bsp);
hap_status_t hap_ble_radio_bsp_destroy(hap_ble_radio_bsp_t *bsp);

#ifdef __cplusplus
}
#endif

#endif
