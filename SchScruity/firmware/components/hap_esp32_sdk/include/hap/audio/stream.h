/* Bounded PCM ingress feeding an ordinary Audio Source. */
#ifndef HAP_AUDIO_STREAM_H
#define HAP_AUDIO_STREAM_H
#include <hap/audio.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct hap_audio_stream hap_audio_stream_t;
/* Owner begins a generation only after the previous Source/Playback stopped.
 * No hardware is activated. Data may be supplied before Playback starts.
 * Generation 0 is invalid; generations are not reused during object lifetime. */
hap_status_t hap_audio_stream_begin(hap_audio_stream_t *, uint64_t *out_generation);
/* Copies one complete, frame-aligned PCM span. Full buffers return WOULD_BLOCK
 * without consuming any bytes; format must match the Source. Late generations
 * return CANCELLED. Ordinary task-safe, not ISR-safe; lock waits use timeout_ms.
 * stop closes ingress and drops the previous generation. No overwrite/drop-oldest. */
hap_status_t hap_audio_stream_write(hap_audio_stream_t *, uint64_t generation,
    const uint8_t *data, uint32_t bytes, uint32_t timeout_ms);
/* HAP_OK seals ingress; pull drains queued PCM then returns END_OF_STREAM.
 * A non-OK terminal status discards queued bytes and fails subsequent pull.
 * TIMEOUT, WOULD_BLOCK and END_OF_STREAM are not valid terminal statuses.
 * The owner must keep consuming/stopping Source; finish is not a drain barrier. */
hap_status_t hap_audio_stream_finish(hap_audio_stream_t *, uint64_t generation,
    hap_status_t terminal_status, uint32_t timeout_ms);
#ifdef __cplusplus
}
#endif
#endif
