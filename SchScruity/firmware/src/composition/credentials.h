#ifndef HAP_FIRMWARE_CREDENTIALS_H
#define HAP_FIRMWARE_CREDENTIALS_H

#include <stdbool.h>

#include <hap/credential.h>
#include <hap/error.h>

#ifdef __cplusplus
extern "C" {
#endif

hap_status_t hap_firmware_credentials_bootstrap(void);
hap_status_t hap_firmware_credentials_shutdown(void);
hap_credential_store_t *hap_firmware_credentials_store(void);

bool hap_firmware_bailian_credentials_available(void);
hap_status_t hap_firmware_bailian_credentials_apply(
    hap_credential_store_t *store);
const char *hap_firmware_bailian_platform_app_id(void);
const char *hap_firmware_bailian_resolve_app_id(const char *product_app_id);

#ifdef __cplusplus
}
#endif

#endif
