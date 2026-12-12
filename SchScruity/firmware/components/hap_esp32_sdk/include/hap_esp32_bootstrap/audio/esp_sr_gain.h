/* ESP32 ESP-SR fixed digital gain and limiter AudioSource for Composition. */
#ifndef HAP_ESP32_BOOTSTRAP_AUDIO_ESP_SR_GAIN_H
#define HAP_ESP32_BOOTSTRAP_AUDIO_ESP_SR_GAIN_H
#include <stddef.h>
#include <stdint.h>
#include <hap/audio.h>
#ifdef __cplusplus
extern "C" {
#endif

/* Supported configuration ABI version; unknown versions are UNSUPPORTED. */
#define HAP_ESP32_ESP_SR_GAIN_CONFIG_VERSION UINT32_C(1)
/* Owned adapter handle; release only after its returned Source is destroyed. */
typedef struct hap_esp32_esp_sr_gain hap_esp32_esp_sr_gain_t;

/* Copied configuration; inner is borrowed and must outlive both outputs.
 * V1 processes mono 16 kHz PCM S16_LE with ESP-SR fixed digital gain, not
 * automatic analogue/digital gain adaptation. It does not change Codec gain.
 * No other consumer may start, stop or pull inner while this source is used.
 */
typedef struct {
  /* Caller sets sizeof(this struct); values smaller than V1 are invalid. */
  uint32_t size;
  /* Caller sets HAP_ESP32_ESP_SR_GAIN_CONFIG_VERSION. */
  uint32_t version;
  /* Borrowed input Source; must satisfy the format and lifetime above. */
  hap_audio_source_t *inner;
  /* Supported V1 gain range: 0..36 dB; 0 adds no gain. No implicit clamping. */
  int32_t gain_db;
  /* 0 disables the vendor limiter; 1 enables it. */
  uint32_t limiter_enabled;
  /* Nonnegative attenuation below full scale: 0..31; 3 means -3 dBFS. */
  uint32_t target_level_dbfs;
} hap_esp32_esp_sr_gain_config_t;

/* ABI metadata plus zero gain, limiter disabled, 0 dBFS target. The caller
 * must supply inner and explicitly choose any desired gain/limiter settings.
 */
#define HAP_ESP32_ESP_SR_GAIN_CONFIG_INITIALIZER                         \
  {(uint32_t)sizeof(hap_esp32_esp_sr_gain_config_t),                     \
   HAP_ESP32_ESP_SR_GAIN_CONFIG_VERSION, NULL, 0, 0U, 0U}

/* Passive create; returns a mono AudioSource and its adapter, both owned by
 * the caller. Algorithm state is allocated on start and released on stop.
 * Failed start rolls back allocations and permits retry. Failed inner stop
 * retains state and ownership for retry. Successful stop cancels in-flight
 * pull and discards partial input/output; restart creates fresh DSP state.
 * Pull accepts capacities >= 2 bytes, carries incomplete 10 ms frames across
 * inner timeouts, and reports UNKNOWN timestamps (latency is not measured).
 * Processing runs in the caller's task; its stack must cover ESP-SR processing.
 * Task context only, never ISR. Serialize create/destroy/start/stop calls;
 * concurrent Source stop and pull use the public Source cancellation contract.
 * Invalid values return INVALID_ARGUMENT; unsupported version/format returns
 * UNSUPPORTED; allocation failure returns NO_MEMORY. Native processing failure
 * returns PROVIDER and is retained until restart; valid output already produced
 * is returned first, with the failure observable on the next pull.
 * On create failure both outputs are NULL and inner remains borrowed.
 */
hap_status_t hap_esp32_bootstrap_esp_sr_gain_create(
    const hap_esp32_esp_sr_gain_config_t *config,
    hap_esp32_esp_sr_gain_t **out_gain, hap_audio_source_t **out_source);

/* Stop/destroy the returned Source first, then destroy this adapter, then
 * destroy inner. Returns INVALID_STATE while the returned Source exists.
 */
hap_status_t hap_esp32_bootstrap_esp_sr_gain_destroy(
    hap_esp32_esp_sr_gain_t *gain);
#ifdef __cplusplus
}
#endif
#endif
