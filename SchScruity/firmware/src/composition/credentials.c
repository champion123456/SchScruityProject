#include "credentials.h"

#include <stddef.h>

#include "esp_log.h"

#include <hap_esp32_bootstrap/credential/nvs.h>

static char const *const TAG = "hap_credentials";
static hap_credential_store_t *s_credential_store = NULL;

#ifndef HAP_FIRMWARE_HAS_INJECTED_CREDENTIALS
bool hap_firmware_bailian_credentials_available(void)
{
    return false;
}

hap_status_t hap_firmware_bailian_credentials_apply(
    hap_credential_store_t *store)
{
    (void)store;
    return HAP_ERROR_NOT_FOUND;
}

const char *hap_firmware_bailian_platform_app_id(void)
{
    return "";
}
#endif

hap_status_t hap_firmware_credentials_bootstrap(void)
{
    if (s_credential_store != NULL)
    {
        return HAP_ERROR_INVALID_STATE;
    }
    if (!hap_firmware_bailian_credentials_available())
    {
        ESP_LOGI(TAG, "Bailian provider disabled: no compiled credentials");
        return HAP_OK;
    }

    hap_esp32_nvs_credential_store_config_t const config =
        HAP_ESP32_NVS_CREDENTIAL_STORE_CONFIG_INITIALIZER(
            "nvs", "hap_credentials");
    hap_status_t status =
        hap_esp32_bootstrap_nvs_credential_store_create(
            &config, &s_credential_store);
    if (status != HAP_OK)
    {
        s_credential_store = NULL;
        ESP_LOGE(TAG, "credential store create failed status=%d", status);
        return status;
    }

    status = hap_firmware_bailian_credentials_apply(s_credential_store);
    if (status != HAP_OK)
    {
        ESP_LOGE(TAG, "Bailian credentials apply failed status=%d", status);
        (void)hap_esp32_bootstrap_nvs_credential_store_destroy(
            s_credential_store);
        s_credential_store = NULL;
        return status;
    }
    ESP_LOGI(TAG, "Bailian credentials applied");
    return HAP_OK;
}

hap_status_t hap_firmware_credentials_shutdown(void)
{
    if (s_credential_store == NULL)
    {
        return HAP_ERROR_INVALID_STATE;
    }
    hap_status_t const status =
        hap_esp32_bootstrap_nvs_credential_store_destroy(
            s_credential_store);
    if (status == HAP_OK)
    {
        s_credential_store = NULL;
    }
    return status;
}

hap_credential_store_t *hap_firmware_credentials_store(void)
{
    return s_credential_store;
}

const char *hap_firmware_bailian_resolve_app_id(
    const char *product_app_id)
{
    if (product_app_id != NULL && product_app_id[0] != '\0')
    {
        return product_app_id;
    }
    return hap_firmware_bailian_platform_app_id();
}
