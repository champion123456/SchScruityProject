/*
 * 统一错误码。所有可失败的公共操作使用 hap_status_t 报告状态，
 * 值域稳定，不暴露平台原生 errno。hap_status_name() 可用于日志。
 */
#ifndef HAP_ERROR_H
#define HAP_ERROR_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef int32_t hap_status_t;

/* These framework-owned values are stable and never expose native errno values. */
#define HAP_OK ((hap_status_t)0)
#define HAP_ERROR_INVALID_ARGUMENT ((hap_status_t)-1)
#define HAP_ERROR_INVALID_STATE ((hap_status_t)-2)
#define HAP_ERROR_TIMEOUT ((hap_status_t)-3)
#define HAP_ERROR_WOULD_BLOCK ((hap_status_t)-4)
#define HAP_ERROR_UNSUPPORTED ((hap_status_t)-5)
#define HAP_ERROR_NO_MEMORY ((hap_status_t)-6)
#define HAP_ERROR_IO ((hap_status_t)-7)
#define HAP_ERROR_NETWORK ((hap_status_t)-8)
#define HAP_ERROR_AUTHENTICATION ((hap_status_t)-9)
#define HAP_ERROR_PROVIDER ((hap_status_t)-10)
#define HAP_ERROR_CANCELLED ((hap_status_t)-11)
#define HAP_ERROR_NOT_FOUND ((hap_status_t)-12)
#define HAP_ERROR_ALREADY_EXISTS ((hap_status_t)-13)
#define HAP_ERROR_BUFFER_TOO_SMALL ((hap_status_t)-14)
#define HAP_ERROR_END_OF_STREAM ((hap_status_t)-15)
#define HAP_ERROR_PERMISSION_DENIED ((hap_status_t)-16)
#define HAP_ERROR_CAPACITY ((hap_status_t)-17)
/* Storage may contain the old or the new complete value. Recover from the
 * medium before treating either cached state as authoritative or retrying. */
#define HAP_ERROR_COMMIT_UNKNOWN ((hap_status_t)-18)

const char *hap_status_name(hap_status_t status);

#ifdef __cplusplus
}
#endif

#endif
