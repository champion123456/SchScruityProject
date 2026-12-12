#ifndef HAP_BOOTSTRAP_AUDIO_STREAM_H
#define HAP_BOOTSTRAP_AUDIO_STREAM_H
#include <hap/audio/stream.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct {
  uint32_t size, version;
  hap_audio_format_t format;
  uint32_t buffer_bytes;
} hap_audio_stream_config_t;
#define HAP_AUDIO_STREAM_CONFIG_INITIALIZER(format_, bytes_) \
  {sizeof(hap_audio_stream_config_t), 1, (format_), (bytes_)}
/* Passive allocation of a bounded S16 PCM ring and controlled Source. The
 * Source is borrowed by Composition/Playback and owned by Stream. Do not
 * destroy it separately. Source has ordinary Audio lifecycle; stopping it
 * cancels ingress and pull without waiting for future network data.
 * Stop all ingress callers and release Playback's Source borrow before destroy.
 * No worker, hardware, Provider or cloud dependency is created here.
 * Failed destroy retains ownership solely for retry. */
hap_status_t hap_bootstrap_audio_stream_create(const hap_audio_stream_config_t *,
    hap_audio_stream_t **out_stream, hap_audio_source_t **out_source);
hap_status_t hap_bootstrap_audio_stream_destroy(hap_audio_stream_t *);
#ifdef __cplusplus
}
#endif
#endif
