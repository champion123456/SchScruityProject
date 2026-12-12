/* ESP32 ESP-SR synchronous echo-cancellation AudioSource for Composition. */
#ifndef HAP_ESP32_BOOTSTRAP_AUDIO_ESP_SR_AEC_H
#define HAP_ESP32_BOOTSTRAP_AUDIO_ESP_SR_AEC_H
#include <stdint.h>
#include <hap/audio.h>
#ifdef __cplusplus
extern "C" {
#endif
#define HAP_ESP32_ESP_SR_AEC_CONFIG_VERSION UINT32_C(1)
typedef struct hap_esp32_esp_sr_aec hap_esp32_esp_sr_aec_t;
typedef enum {
  /* Full-duplex modes include the vendor nonlinear residual echo suppressor. */
  HAP_ESP32_AEC_FD_LOW_COST = 0,
  HAP_ESP32_AEC_FD_HIGH_PERFORMANCE = 1,
  /* Speech-recognition modes use linear echo filtering only. They retain
   * more near-end signal but can leave speech-like residual echo. */
  HAP_ESP32_AEC_SR_LOW_COST = 2,
  HAP_ESP32_AEC_SR_HIGH_PERFORMANCE = 3
} hap_esp32_aec_mode_t;
typedef enum {
  HAP_ESP32_AEC_NLP_NORMAL = 0,
  HAP_ESP32_AEC_NLP_AGGRESSIVE = 1,
  HAP_ESP32_AEC_NLP_VERY_AGGRESSIVE = 2
} hap_esp32_aec_nlp_level_t;
/* Copied configuration. One microphone and one synchronous hardware playback
 * reference are selected from a borrowed 16 kHz S16_LE interleaved source
 * (2..4 channels). Indices describe the actual source order, not ADC numbers.
 * The inner source must outlive this adapter; no other consumer may start,
 * stop or pull it while the adapter is in use. No resource ownership transfer.
 */
typedef struct {
  uint32_t size;
  uint32_t version;
  hap_audio_source_t *inner;
  uint32_t microphone_channel;
  uint32_t reference_channel;
  hap_esp32_aec_mode_t mode;
  /* Validated for every mode; effective only for the two FD modes. */
  hap_esp32_aec_nlp_level_t nlp_level;
  /* Power of two: 1, 2, 4, 8 or 16. ESP-SR recommends 4. Larger values
   * require more memory. Non-power-of-two FFT lengths are rejected. */
  uint32_t filter_length;
  /* 1 allocates algorithm state and aligned PCM in PSRAM; 0 uses internal
   * RAM. No fallback: unavailable requested memory fails construction. */
  uint32_t use_external_ram;
} hap_esp32_esp_sr_aec_config_t;
/* Passive create. Returns mono 16 kHz source; the caller owns both outputs.
 * Uses ESP-SR AEC directly, with no VAD, KWS, beamforming or cloud control.
 * Pull serializes processing, accepts any capacity >= 2 (rounded down to
 * whole samples), and carries incomplete algorithm/input/output frames.
 * Output timestamps are UNKNOWN (algorithmic latency is not measured).
 * Inner timeout keeps partial input; successful stop discards partial frames
 * and cancels/waits for in-flight pull. Restart resets the adaptive filter.
 * Calls must be from a task with sufficient stack for ESP-SR processing.
 * On failure both outputs are NULL and the inner source remains borrowed.
 */
hap_status_t hap_esp32_bootstrap_esp_sr_aec_create(
    const hap_esp32_esp_sr_aec_config_t *config,
    hap_esp32_esp_sr_aec_t **out_aec, hap_audio_source_t **out_source);
/* First stop and destroy the returned source, then destroy this adapter;
 * only then destroy the borrowed inner source. Adapter destruction returns
 * INVALID_STATE while its returned source still exists. */
hap_status_t hap_esp32_bootstrap_esp_sr_aec_destroy(hap_esp32_esp_sr_aec_t *aec);
#ifdef __cplusplus
}
#endif
#endif
