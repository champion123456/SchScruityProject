/* Expiring output leases. Product decides policy; output owners enforce it. */
#ifndef HAP_OUTPUT_GRANT_H
#define HAP_OUTPUT_GRANT_H
#include <hap/time.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct hap_output_grant hap_output_grant_t;
typedef enum { HAP_OUTPUT_AUDIO, HAP_OUTPUT_DISPLAY } hap_output_channel_t;
/* Creates a unique, non-reused lease id. Deadlines use the injected monotonic
 * clock; zero denies that channel, UINT64_MAX has no expiry. At most 8 live
 * leases. No policy about quiet hours, user intent or priorities is imposed.
 * A lease is immutable: revoke and issue to change it. Queued requests retain
 * their original id and cannot inherit a later authorization. */
hap_status_t hap_output_grant_issue(hap_output_grant_t *, uint64_t audio_until_us,
                                  uint64_t display_until_us, uint64_t *out_id);
hap_status_t hap_output_grant_revoke(hap_output_grant_t *, uint64_t id);
hap_status_t hap_output_grant_revoke_all(hap_output_grant_t *);
/* Check at the output boundary, not just admission. CANCELLED means unknown,
 * revoked or expired. Check failure must not enable output. remaining_us is
 * the maximum budget before expiry. APIs wait at most 10ms for their metadata
 * lock (WOULD_BLOCK on exhaustion); no Provider I/O runs under that lock.
 * Revocation is observed by owners on their next control/PCM boundary; already
 * submitted hardware buffers require the owner's cancellation barrier. */
/* Playback bounds each drain wait by both the request and remaining lease,
 * capping each drain wait at 10ms and rechecking revocation on return. It confirms authorization again
 * before committing DRAINED; expiry/revocation selects interruption instead.
 * Sub-millisecond lease tails are treated as expired at the millisecond audio
 * SPI boundary. This is not a zero-latency hardware cutoff: physical silence
 * is confirmed only by the Sink interrupt barrier. */
hap_status_t hap_output_grant_check(hap_output_grant_t *, uint64_t id,
                                  hap_output_channel_t, uint64_t *remaining_us);
#ifdef __cplusplus
}
#endif
#endif
