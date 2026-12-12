/*
 * ESP32 WiFi STA Network —— 平台 Bootstrap 层：WiFi 站点模式网络 Provider
 *
 * 基于 ESP-IDF WiFi STA 实现 Network Provider SPI，创建公共 hap_network_t。
 */
#ifndef HAP_ESP32_BOOTSTRAP_NETWORK_WIFI_STA_H
#define HAP_ESP32_BOOTSTRAP_NETWORK_WIFI_STA_H

#include <stdint.h>

#include <hap/credential.h>
#include <hap/network.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_ESP32_WIFI_STA_NETWORK_CONFIG_VERSION UINT32_C(2)

typedef enum {
  HAP_ESP32_WIFI_POWER_SAVE_NONE = 0, /* No modem sleep; lowest receive latency. */
  HAP_ESP32_WIFI_POWER_SAVE_MIN_MODEM = 1, /* Wake at each DTIM beacon. */
  HAP_ESP32_WIFI_POWER_SAVE_MAX_MODEM = 2 /* Wake at the STA listen interval. */
} hap_esp32_wifi_power_save_t;

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_credential_store_t *credential_store;
  /* Framework Network observer task stack in bytes; 0 uses ESP-IDF default. */
  uint32_t callback_task_stack_size_bytes;
  /* Applied at Network start. NONE is the performance-first default; modem
   * sleep reduces power at the cost of receive latency. Unknown values are
   * rejected at create. This setting belongs to the single Wi-Fi owner. */
  hap_esp32_wifi_power_save_t power_save;
} hap_esp32_wifi_sta_network_config_t;

#define HAP_ESP32_WIFI_STA_NETWORK_CONFIG_INITIALIZER(credential_store_)     \
  {(uint32_t)sizeof(hap_esp32_wifi_sta_network_config_t),                    \
   HAP_ESP32_WIFI_STA_NETWORK_CONFIG_VERSION, (credential_store_),           \
   UINT32_C(0), HAP_ESP32_WIFI_POWER_SAVE_NONE}

/*
 * Creates the ESP-IDF Wi-Fi STA implementation of the Framework Network SPI.
 * No ESP-IDF global networking resource is initialized until generic Network
 * start. credential_store is borrowed through Network destroy.
 *
 * ESP-IDF Wi-Fi is process-global, so at most one live HAP Wi-Fi owner may
 * exist across this STA Factory and the Wi-Fi Provisioning Factory. Either
 * Factory returns HAP_ERROR_ALREADY_EXISTS while the other owns esp_wifi.
 * A failed create releases its untransferred owner claim. All consumers borrow
 * the one Composition-owned hap_network_t; they must not initialize or destroy
 * Wi-Fi independently.
 *
 * callback_task_stack_size_bytes configures the Framework-owned task that
 * serializes Network observer callbacks. Zero selects the ESP-IDF platform
 * default; products with deeper observer call paths may provide an explicit
 * byte count without replacing the Wi-Fi backend.
 *
 * Lifecycle after create uses hap_bootstrap_network_start/connect/disconnect,
 * quiesce/stop/destroy. Factory and lifecycle calls are owner-serialized and
 * are not ISR-safe.
 * For this STA implementation, disconnect with HAP_NETWORK_NO_WAIT_MS returns
 * HAP_ERROR_WOULD_BLOCK without initiating disconnection. Retry with a nonzero
 * timeout to disconnect.
 */
hap_status_t hap_esp32_bootstrap_wifi_sta_network_create(
    const hap_esp32_wifi_sta_network_config_t *config,
    hap_network_t **out_network);

#define HAP_ESP32_WIFI_RX_BUFFER_CONFIG_VERSION UINT32_C(1)
typedef struct {
  uint32_t size;
  uint32_t version;
  uint32_t static_rx_buffer_count;
  /* Zero explicitly means IDF unlimited allocation, not a default value. */
  uint32_t dynamic_rx_buffer_count;
  uint32_t rx_block_ack_window;
} hap_esp32_wifi_rx_buffer_config_t;

/* Same ownership/lifecycle as create; copies rx_buffers during passive create.
 * NULL preserves the SDK's compiled WIFI_INIT_CONFIG_DEFAULT values. Otherwise
 * all three fields are explicit and overwrite the IDF init structure on every
 * start, including restarts. No sdkconfig macros are baked into this argument.
 * Product Composition may pass its own CONFIG_ESP_WIFI_* values here: changing
 * Product sdkconfig alone cannot change defaults compiled inside a binary SDK.
 *
 * Static count is 2..25 (2..128 on Wi-Fi HE targets), dynamic count 0..128
 * (0..1024 when the SDK enables LWIP window scaling), and BA window 2..32
 * (2..64 on HE). A finite dynamic count must be >= static count and BA window;
 * BA window must be <= twice static count. Invalid fields return
 * INVALID_ARGUMENT with *out_network=NULL before acquiring the Wi-Fi owner.
 * Other Wi-Fi init fields keep SDK defaults; RF ownership remains exclusive. */
hap_status_t hap_esp32_bootstrap_wifi_sta_network_create_with_rx_buffers(
    const hap_esp32_wifi_sta_network_config_t *config,
    const hap_esp32_wifi_rx_buffer_config_t *rx_buffers,
    hap_network_t **out_network);

/* One-shot SNTP synchronization; the client is stopped before return. */
hap_status_t hap_esp32_bootstrap_wifi_sta_network_sync_time(
    hap_network_t *network, const char *server, uint32_t timeout_ms);

#ifdef __cplusplus
}
#endif

#endif
