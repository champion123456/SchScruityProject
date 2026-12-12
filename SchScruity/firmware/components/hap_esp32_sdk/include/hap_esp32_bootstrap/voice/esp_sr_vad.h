/* ESP-SR standalone voice activity detector for Product Composition. */
#ifndef HAP_ESP32_BOOTSTRAP_VOICE_ESP_SR_VAD_H
#define HAP_ESP32_BOOTSTRAP_VOICE_ESP_SR_VAD_H

#include <stdint.h>
#include <hap/error.h>
#include <hap/voice/activity_detector.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_ESP32_SR_VAD_CONFIG_VERSION UINT32_C(1)

typedef struct {
  uint32_t size;
  uint32_t version;
  /* ESP-SR operating mode, 0..4. Higher values classify speech more
   * restrictively. The default is 0 (Normal), without acoustic tuning. */
  uint32_t mode;
} hap_esp32_sr_vad_config_t;

#define HAP_ESP32_SR_VAD_CONFIG_INITIALIZER \
  {sizeof(hap_esp32_sr_vad_config_t), HAP_ESP32_SR_VAD_CONFIG_VERSION, 0}

/* Requires the esp32-esp-sr-vad Feature and the Product's esp-sr dependency.
 * Passive create; config is copied. The detector borrows no AudioSource,
 * creates no task and requires no model partition. It synchronously examines
 * mono 16 kHz PCM S16_LE in 10 ms blocks, retaining at most 159 partial
 * samples between process calls. Caller PCM is never modified or retained.
 * Each reset clears partial input and replaces the native VAD instance so
 * activity history cannot cross turns. Native allocation failure is reported
 * by reset; processing is unavailable until reset succeeds.
 * The adapter only classifies activity: VoiceSession owns the continuous
 * silence threshold. Composition destroys it after its VoiceSession releases
 * the borrow, using hap_bootstrap_voice_activity_detector_destroy().
 * On failure a valid out_detector is NULL and ownership is not transferred. */
hap_status_t hap_esp32_bootstrap_sr_vad_create(
    const hap_esp32_sr_vad_config_t *config,
    hap_voice_activity_detector_t **out_detector);

#ifdef __cplusplus
}
#endif

#endif
