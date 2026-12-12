/*
 * Credential Store —— Product API 层：凭据存储抽象
 *
 * 不透明凭据存储句柄。Product Behavior 不直接读取 Secret 字节。
 */
#ifndef HAP_CREDENTIAL_H
#define HAP_CREDENTIAL_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct hap_security hap_credential_store_t;

typedef uint32_t hap_credential_id_t;
#define HAP_CREDENTIAL_WIFI_SSID UINT32_C(1)
#define HAP_CREDENTIAL_WIFI_PSK UINT32_C(2)
#define HAP_CREDENTIAL_AGENT_TOKEN UINT32_C(5)

#ifdef __cplusplus
}
#endif

#endif
