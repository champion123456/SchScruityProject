/*
 * Network Bootstrap —— Composition 层：Network 生命周期管理
 */
#ifndef HAP_BOOTSTRAP_NETWORK_H
#define HAP_BOOTSTRAP_NETWORK_H

#include <stdint.h>

#include <hap/network.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_NETWORK_NO_WAIT_MS UINT32_C(0)
#define HAP_NETWORK_WAIT_FOREVER_MS UINT32_MAX

/*
 * Lifecycle is owner-serialized:
 *
 *   CREATED/STOPPED --start--> STARTED/OFFLINE
 *   STARTED/OFFLINE --connect--> STARTED/ONLINE
 *   STARTED/ONLINE --disconnect--> STARTED/OFFLINE
 *   STARTED/OFFLINE --quiesce--> QUIESCED --stop--> STOPPED
 *
 * connect/disconnect accept relative milliseconds. Zero never waits, finite
 * expiry returns TIMEOUT, and UINT32_MAX waits forever. A failed call does not
 * itself commit the requested state. Backends must fence late completion from
 * being reported as successful requested completion; an independently
 * observed physical link change may still arrive through Provider ingress.
 */
hap_status_t hap_bootstrap_network_start(hap_network_t *network);
/*
 * With HAP_NETWORK_NO_WAIT_MS, HAP_ERROR_WOULD_BLOCK means this call did not
 * obtain a connection completion result. It does not cancel ongoing
 * provisioning. Observe subsequent Network events or hap_network_get_state()
 * for the connection state.
 */
hap_status_t hap_bootstrap_network_connect(hap_network_t *network,
                                           uint32_t timeout_ms);
/*
 * With HAP_NETWORK_NO_WAIT_MS, HAP_ERROR_WOULD_BLOCK means this call did not
 * obtain a disconnection completion result; it does not guarantee the request
 * was accepted. Follow the backend's retry requirements. An accepted request
 * may continue; observe Network events or hap_network_get_state() for its result.
 */
hap_status_t hap_bootstrap_network_disconnect(hap_network_t *network,
                                              uint32_t timeout_ms);

/*
 * quiesce closes Provider ingress and is a callback barrier. It requires an
 * OFFLINE Network. stop releases running Provider resources after quiesce.
 */
hap_status_t hap_bootstrap_network_quiesce(hap_network_t *network);
hap_status_t hap_bootstrap_network_stop(hap_network_t *network);

/* A running or merely quiesced Network must be stopped before destroy. */
hap_status_t hap_bootstrap_network_destroy(hap_network_t *network);

#ifdef __cplusplus
}
#endif

#endif
