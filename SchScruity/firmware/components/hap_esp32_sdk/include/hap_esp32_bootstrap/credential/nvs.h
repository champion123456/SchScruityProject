/*
 * ESP32 NVS Credential Store —— 平台 Bootstrap 层：基于 NVS 的凭据存储
 *
 * 使用 ESP-IDF NVS 分区实现公共 hap_credential_store_t。
 */
#ifndef HAP_ESP32_BOOTSTRAP_CREDENTIAL_NVS_H
#define HAP_ESP32_BOOTSTRAP_CREDENTIAL_NVS_H

#include <stdint.h>

#include <hap/credential.h>
#include <hap/error.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_ESP32_NVS_CREDENTIAL_STORE_CONFIG_VERSION UINT32_C(1)

typedef struct {
  uint32_t size;
  uint32_t version;
  const char *partition_label; /* 必填且非空；默认 NVS 分区显式填写 "nvs"。 */
  const char *namespace_name;  /* 必填且非空。 */
} hap_esp32_nvs_credential_store_config_t;

#define HAP_ESP32_NVS_CREDENTIAL_STORE_CONFIG_INITIALIZER(                 \
    partition_label_, namespace_name_)                                     \
  {(uint32_t)sizeof(hap_esp32_nvs_credential_store_config_t),              \
   HAP_ESP32_NVS_CREDENTIAL_STORE_CONFIG_VERSION, (partition_label_),      \
   (namespace_name_)}

/*
 * Creates an NVS-backed Credential Store. partition_label and namespace_name
 * must both be non-NULL and non-empty; NULL does not select ESP-IDF's default
 * NVS partition. Pass "nvs" explicitly to use the default partition table
 * entry. Both strings are borrowed only for this call. The returned store is
 * owned by Composition. All adapters borrowing it must be destroyed before the
 * store is destroyed. Uses the shared HAP NVS Store implementation without
 * changing Slot keys or Blob bytes; namespace_name is at most 15 bytes.
 * External namespace maintenance requires destroying this owner first.
 */
hap_status_t hap_esp32_bootstrap_nvs_credential_store_create(
    const hap_esp32_nvs_credential_store_config_t *config,
    hap_credential_store_t **out_store);

/*
 * Development-only injection path. The exact byte span is copied to NVS
 * before return; it need not include a trailing NUL. The caller retains the
 * input buffer, and this function neither modifies nor erases it. The caller
 * must securely erase every temporary plaintext copy after this call returns.
 *
 * This is not SoftAP provisioning, device activation, ownership binding,
 * or production secret protection. NVS-at-rest protection remains a product
 * flash-encryption and security-policy responsibility.
 */
hap_status_t hap_esp32_bootstrap_nvs_credential_store_provision_development(
    hap_credential_store_t *store, hap_credential_id_t credential_id,
    const uint8_t *value, uint32_t value_size);

/* Owner-serialized. No adapter may still borrow store when this is called. */
hap_status_t hap_esp32_bootstrap_nvs_credential_store_destroy(
    hap_credential_store_t *store);

#ifdef __cplusplus
}
#endif

#endif
