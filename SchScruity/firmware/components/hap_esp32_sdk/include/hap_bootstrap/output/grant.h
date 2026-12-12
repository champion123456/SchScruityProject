#ifndef HAP_BOOTSTRAP_OUTPUT_GRANT_H
#define HAP_BOOTSTRAP_OUTPUT_GRANT_H
#include <hap/output/grant.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Passive create borrows a nonblocking monotonic clock until destroy. All
 * output borrowers must be stopped/destroyed before destroying the grant. */
hap_status_t hap_bootstrap_output_grant_create(hap_clock_t *, hap_output_grant_t **);
hap_status_t hap_bootstrap_output_grant_destroy(hap_output_grant_t *);
#ifdef __cplusplus
}
#endif
#endif
