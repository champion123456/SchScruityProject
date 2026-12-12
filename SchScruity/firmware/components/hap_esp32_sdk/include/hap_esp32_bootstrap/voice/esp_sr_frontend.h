/* ESP-SR AEC + microphone array + VAD + WakeNet in one acoustic pipeline. */
#ifndef HAP_ESP32_BOOTSTRAP_VOICE_ESP_SR_FRONTEND_H
#define HAP_ESP32_BOOTSTRAP_VOICE_ESP_SR_FRONTEND_H
#include <hap/audio.h>
#include <hap/kws.h>
#include <hap_extension/voice/frontend.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct {
  uint32_t size, version;
  hap_audio_source_t *capture;
  hap_kws_wake_word_t wake_word;
  uint32_t feed_worker_stack_bytes;
  uint32_t speech_rms_floor; /* 1..32767, post-AFE PCM; excludes VAD hangover. */
  uint32_t capture_worker_stack_bytes;
  uint32_t fetch_worker_stack_bytes;
  /* Nonzero places capture/fetch stacks in PSRAM. Consumer must enable
   * FREERTOS_TASK_CREATE_ALLOW_EXT_MEM and provide initialized PSRAM.
   * Feed retains an internal stack: model mapping can freeze the caches. */
  uint32_t capture_fetch_stack_in_external_memory;
} hap_esp32_sr_frontend_config_t;
#define HAP_ESP32_SR_FRONTEND_CONFIG_INITIALIZER(capture_, word_) \
  {sizeof(hap_esp32_sr_frontend_config_t),3,(capture_),(word_),8192,180,4096,4096,0}
/* Requires the esp32-esp-sr-frontend Feature (ESP32-S3 SDK, not ESP32-C3).
 * Full AEC/BSS AFE support is separate from standalone WakeNet support.
 * Passive, exclusive borrow of stopped controlled capture until Frontend
 * destroy. Capture is synchronous [mic1,mic2,reference] S16 at 16k/24k. The
 * 24->16 conversion uses a shared-phase 64-tap low-pass FIR for all channels.
 * No second KWS/VAD/AEC owner is created. Capture/FIR passes three bounded
 * native-chunk slots to feed (the chunk size, at most 4096 frames, is validated
 * at start; the built-in model uses 1024 frames / 6144 bytes per slot).
 * Capture runs on core 1 at priority 6; it pauses before a generation reset.
 * The native fetch worker, including WakeNet inference, runs on core 1 at
 * priority 5 and copies output through three slots (at most 2048 samples each)
 * to the Voice Input worker. No native output pointer escapes the adapter.
 * The feed worker runs at FreeRTOS
 * priority 6 on core 0 and the native downstream worker at 5 on core 1;
 * supported targets built with one core use core 0 for all of these workers.
 * capture waits provide
 * scheduling idle time, without a forced delay after each AFE submission.
 * All runtime resources are prepared
 * on start and released beyond stop barriers, including failed starts.
 * stop first closes Source ingress and cancels accepted pulls, then joins
 * the workers and releases pipeline resources. Recovery cannot reactivate
 * Source after this barrier; failed stop retains resources for retry.
 * Only the four Framework built-in wake words are accepted; srmodels must
 * contain exactly the chosen WakeNet and optional NS/VAD, never MultiNet.
 * Custom words/frontends instead use the unrestricted Frontend Provider SPI.
 * Native WakeNet supplies a detection frame and word length, not an exact
 * phoneme endpoint. wake_end_sample is conservatively the end of that output
 * frame. VAD cache preceding the authorized boundary is not replayed. Speech
 * beginning inside that boundary frame may be trimmed; acoustic acceptance
 * must include connected wake+command speech. UNKNOWN capture timestamps
 * mark reference discontinuity and close the active authorized segment.
 * Digital reference alignment does not imply acoustic AEC quality; microphone,
 * speaker, gain and physical delay require target validation. */
hap_status_t hap_esp32_bootstrap_sr_frontend_create(const hap_esp32_sr_frontend_config_t *, hap_voice_frontend_t **);
#ifdef __cplusplus
}
#endif
#endif
