/* ESP32 ESP-SR dual-microphone AEC/BSS AudioSource for Composition. */
#ifndef HAP_ESP32_BOOTSTRAP_AUDIO_ESP_SR_ARRAY_H
#define HAP_ESP32_BOOTSTRAP_AUDIO_ESP_SR_ARRAY_H
#include <stddef.h>
#include <stdint.h>
#include <hap/audio.h>
#include <hap_esp32_bootstrap/audio/esp_sr_aec.h>
#ifdef __cplusplus
extern "C" {
#endif

/* Supported configuration ABI version; unknown versions are UNSUPPORTED. */
#define HAP_ESP32_ESP_SR_ARRAY_CONFIG_VERSION UINT32_C(1)
/* Owned adapter handle; release only after its returned Source is destroyed. */
typedef struct hap_esp32_esp_sr_array hap_esp32_esp_sr_array_t;

/* Copied configuration. inner is a borrowed, synchronous, interleaved 3..4
 * channel 16 kHz PCM S16_LE Source. Indices describe actual PCM order, not
 * ADC numbers or a Board ID; the two microphones and reference must differ.
 * V1 requires a playback reference and selects AFE_TYPE_SR/HIGH_PERF with
 * AEC and BSS enabled, native NS/AGC/VAD/WakeNet disabled, and unity gain.
 * It therefore replaces the single-mic AEC stage, rather than following it.
 * ESP-SR uses MORE_PSRAM allocation; aligned adapter PCM also requires PSRAM.
 * There is no internal-memory fallback or requirement to use Board Catalog.
 */
typedef struct {
  /* Caller sets sizeof(this struct); values smaller than V1 are invalid. */
  uint32_t size;
  /* Caller sets HAP_ESP32_ESP_SR_ARRAY_CONFIG_VERSION. */
  uint32_t version;
  /* Borrowed input Source; must satisfy the format and lifetime above. */
  hap_audio_source_t *inner;
  /* Distinct zero-based microphone indices, each below inner channel count. */
  uint32_t microphone_channels[2];
  /* Zero-based playback-reference index, distinct from both microphones. */
  uint32_t reference_channel;
  /* V1 supports SR_HIGH_PERFORMANCE. Other modes return UNSUPPORTED. */
  hap_esp32_aec_mode_t aec_mode;
  /* Power of two: 1, 2, 4, 8 or 16; must be explicitly selected. */
  uint32_t filter_length;
  /* ESP32-S3 vendor worker core: 0 or 1. */
  uint32_t worker_core;
  /* Vendor task priority: 1..(configMAX_PRIORITIES - 1), never idle priority. */
  uint32_t worker_priority;
  /* Bounded vendor ring: 8..64 frames. Input is throttled while fetch stalls. */
  uint32_t ring_buffer_frames;
} hap_esp32_esp_sr_array_config_t;

/* Sets only ABI metadata; the caller must provide valid channel, algorithm
 * and worker/ring configuration. No board or acoustic preset is selected.
 */
#define HAP_ESP32_ESP_SR_ARRAY_CONFIG_INITIALIZER                        \
  {(uint32_t)sizeof(hap_esp32_esp_sr_array_config_t),                    \
   HAP_ESP32_ESP_SR_ARRAY_CONFIG_VERSION, NULL, {0U, 0U}, 0U,            \
   HAP_ESP32_AEC_FD_LOW_COST, 0U, 0U, 0U, 0U}

/* Passive create; no vendor worker or capture is started until Source start.
 * The caller owns both outputs. inner must outlive them; only this adapter
 * may start/stop/pull inner while active. Start failure releases algorithm,
 * worker and PCM allocations. Stop first cancels the inner pull, then waits
 * for processing and releases the vendor pipeline; failure retains state
 * and ownership for retry. Restart discards old samples and adaptive state.
 * Pull accepts capacities >= 2 bytes and preserves partial frames across
 * inner timeouts. No-output/warmup is TIMEOUT, not a fabricated silent frame.
 * Output is mono 16 kHz with UNKNOWN timestamps; acoustic latency and worker
 * stack budget require target measurement. No cloud/full-duplex mode changes.
 * Task context only, never ISR. Serialize create/destroy/start/stop calls;
 * concurrent Source stop and pull use the public Source cancellation contract.
 * Invalid values return INVALID_ARGUMENT; unsupported version/mode/format
 * returns UNSUPPORTED; allocation failure returns NO_MEMORY. Malformed native
 * output or processing failure returns PROVIDER and is retained until restart;
 * valid output already produced is returned before that failure on next pull.
 * On create failure both outputs are NULL and inner remains borrowed.
 */
hap_status_t hap_esp32_bootstrap_esp_sr_array_create(
    const hap_esp32_esp_sr_array_config_t *config,
    hap_esp32_esp_sr_array_t **out_array, hap_audio_source_t **out_source);

/* Stop/destroy the returned Source before destroying this adapter, then
 * destroy inner. Returns INVALID_STATE while the returned Source exists.
 */
hap_status_t hap_esp32_bootstrap_esp_sr_array_destroy(
    hap_esp32_esp_sr_array_t *array);
#ifdef __cplusplus
}
#endif
#endif
