/* ESP32 NVS Settings -- default Composition factory for Product Settings. */
#ifndef HAP_ESP32_BOOTSTRAP_SETTINGS_NVS_H
#define HAP_ESP32_BOOTSTRAP_SETTINGS_NVS_H

#include <stdint.h>

#include <hap/error.h>
#include <hap/settings.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_ESP32_NVS_SETTINGS_STORE_CONFIG_VERSION UINT32_C(1)
/* Per-value limit of this small-settings Provider; not NVS total capacity. */
#define HAP_ESP32_NVS_SETTINGS_MAX_VALUE_SIZE_BYTES UINT32_C(1984)

typedef uint32_t hap_esp32_nvs_settings_partition_ownership_t;
#define HAP_ESP32_NVS_SETTINGS_PARTITION_SHARED UINT32_C(1)
#define HAP_ESP32_NVS_SETTINGS_PARTITION_OWNED UINT32_C(2)

typedef struct {
  uint32_t size;
  uint32_t version;
  /* Existing data/nvs partition from the Product partition table. */
  const char *partition_label;
  /* Non-empty NVS namespace, at most 15 bytes excluding the terminator. */
  const char *product_namespace;
  hap_esp32_nvs_settings_partition_ownership_t partition_ownership;
} hap_esp32_nvs_settings_store_config_t;

#define HAP_ESP32_NVS_SETTINGS_STORE_CONFIG_INITIALIZER(                   \
    partition_label_, namespace_)                                          \
  {(uint32_t)sizeof(hap_esp32_nvs_settings_store_config_t),                \
   HAP_ESP32_NVS_SETTINGS_STORE_CONFIG_VERSION, (partition_label_),        \
   (namespace_), HAP_ESP32_NVS_SETTINGS_PARTITION_SHARED}

/*
 * Creates a HAP Settings Store with the NVS Provider wired in. Both strings
 * are borrowed only for this call. SHARED initializes idempotently, never
 * erases or deinitializes the partition, and is appropriate for default NVS
 * shared with NimBLE/Wi-Fi. OWNED deinitializes its dedicated partition when
 * the Provider stops. Neither mode performs implicit erase or migration.
 * Each namespace has one Settings Store owner; OWNED also requires exclusive
 * ownership of the partition across all NVS consumers. No Board is required.
 * The passive factory reserves the whole namespace until successful destroy,
 * including stopped and failed-stop objects. Conflicting HAP Settings/Record
 * factories return ALREADY_EXISTS. Record Store must use a different namespace
 * (and a different partition when Settings is OWNED); factory reset erases all
 * keys in this namespace. Composition must also exclude conflicting raw NVS
 * consumers, which are outside the factory claim mechanism.
 * An ambiguous Settings value write returns COMMIT_UNKNOWN and quarantines
 * the partition for all HAP NVS consumers until reboot. Known pre-write
 * failures retain their ordinary error status and do not quarantine.
 * A Record Store COMMIT_UNKNOWN on the shared partition also blocks Settings
 * start/read/write/remove/clear with COMMIT_UNKNOWN until reboot. Operations
 * are serialized with quarantine publication; already-started instances do
 * not bypass it. quiesce/stop/destroy remain available for cleanup.
 * Reopening or recreating the Store does not clear quarantine. After reboot,
 * read the recovered value before deciding whether to retry the request;
 * neither the pre-write cache nor the requested value proves durable success.
 * Failed OWNED deinitialization retains the Store for stop() retry; its NVS
 * handle is already closed, so factory reset is no longer available then.
 * Values use Blob storage with IDs 1..UINT32_MAX. The per-value limit is
 * HAP_ESP32_NVS_SETTINGS_MAX_VALUE_SIZE_BYTES; total capacity depends on the
 * partition and other consumers, and cannot be promised as a static total.
 */
hap_status_t hap_esp32_bootstrap_nvs_settings_store_create(
    const hap_esp32_nvs_settings_store_config_t *config,
    hap_settings_store_t **out_store);

#ifdef __cplusplus
}
#endif

#endif
