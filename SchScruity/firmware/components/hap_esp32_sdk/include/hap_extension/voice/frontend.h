/* Replaceable acoustic Frontend SPI: one capture/processing owner. */
#ifndef HAP_EXTENSION_VOICE_FRONTEND_H
#define HAP_EXTENSION_VOICE_FRONTEND_H
#include <hap_extension/audio/provider.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct hap_voice_frontend hap_voice_frontend_t;
typedef struct {
  uint32_t size, version;
  uint64_t first_sample; /* Continuous 16k output position within this start. */
  uint64_t timestamp_us; /* Time of first sample; UNKNOWN is explicit. */
  uint64_t wake_end_sample; /* Exclusive conservative wake boundary, or UINT64_MAX. */
  uint32_t sample_count, speech, reference_valid, discontinuity;
} hap_voice_frontend_frame_t;
#define HAP_VOICE_FRONTEND_FRAME_INITIALIZER {sizeof(hap_voice_frontend_frame_t), 1,0,HAP_AUDIO_TIMESTAMP_UNKNOWN_US,UINT64_MAX,0,0,0,0}
typedef struct {
  uint32_t size, version;
  /* prepare may partially allocate. Check operation before every activation
   * and between bounded stages; failed prepare still requires stop. All retained
   * resources remain owned until successful stop. No callback borrows op after
   * prepare returns. Native blocking may be isolated/cancelled by any safe
   * implementation; public SPI does not require a particular worker strategy. */
  hap_status_t (*start)(void *, const hap_audio_operation_t *);
  /* Copy mono 16k S16_LE into buffer, <=capacity_samples. No payload borrowed
   * after return. TIMEOUT/WOULD_BLOCK are normal warmup/no-output states. A
   * discontinuity invalidates authorization and resets sample-domain history.
   * It may be reported immediately as a zero-sample control frame, with
   * reference_valid=0, speech=0 and wake_end_sample=UINT64_MAX. After loss of
   * reference/input continuity, no output influenced by the invalid processing
   * history may be marked reference_valid; drain/reset that history first.
   * Wake boundary is in this PCM domain, never a callback wall-time estimate.
   * speech means real activity in this frame, not VAD hangover alone. */
  hap_status_t (*read)(void *, int16_t *, uint32_t capacity_samples,
                       hap_voice_frontend_frame_t *, uint32_t timeout_ms);
  /* Bounded cancellation barrier, including failed start and outstanding I/O.
   * Failure retains all resources; only stop/destroy rules permit release. */
  hap_status_t (*stop)(void *, uint32_t timeout_ms);
  /* Called only after successful stop, or passive create. Failure retains
   * context solely for destroy retry. Success consumes context. */
  hap_status_t (*destroy)(void *);
} hap_voice_frontend_ops_t;
#define HAP_VOICE_FRONTEND_OPS_INITIALIZER(start_, read_, stop_, destroy_) \
  {sizeof(hap_voice_frontend_ops_t),1,(start_),(read_),(stop_),(destroy_)}
/* Passive, copies ops; context ownership transfers only on success. */
hap_status_t hap_voice_frontend_provider_create(const hap_voice_frontend_ops_t *, void *context, hap_voice_frontend_t **);
/* Only untransferred, never started Frontends may be destroyed here. */
hap_status_t hap_voice_frontend_destroy(hap_voice_frontend_t *);
#ifdef __cplusplus
}
#endif
#endif
