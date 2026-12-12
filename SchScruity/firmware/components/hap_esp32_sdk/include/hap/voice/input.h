/* Wake-authorized utterance capture, independent of any playback owner. */
#ifndef HAP_VOICE_INPUT_H
#define HAP_VOICE_INPUT_H
#include <hap/audio.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct hap_voice_input hap_voice_input_t;
typedef enum {
  HAP_VOICE_INPUT_STOPPED, HAP_VOICE_INPUT_STARTING, HAP_VOICE_INPUT_DISABLED,
  HAP_VOICE_INPUT_ARMED, HAP_VOICE_INPUT_WAITING, HAP_VOICE_INPUT_SPEECH,
  HAP_VOICE_INPUT_QUIESCING, HAP_VOICE_INPUT_FAILED
} hap_voice_input_state_t;
typedef struct {
  uint32_t size, version;
  hap_voice_input_state_t state;
  uint64_t generation, turn_id, completed_turn_id;
  uint64_t wake_count, completed_turns, authorized_bytes, consumed_bytes;
  uint64_t window_deadline_us;
  uint32_t enabled, speech_seen, reference_valid;
  hap_status_t error;
} hap_voice_input_status_t;
#define HAP_VOICE_INPUT_STATUS_INITIALIZER {sizeof(hap_voice_input_status_t), 1, HAP_VOICE_INPUT_STOPPED, 0,0,0,0,0,0,0,0,0,0,0,HAP_OK}
/* Nonblocking desired state. Disable immediately closes authorization and
 * invalidates buffered audio, then asynchronously stops physical capture.
 * Re-enable starts a fresh Frontend generation after the stop barrier. A
 * failed/QUIESCING object requires Bootstrap stop/start, not enabled=true.
 * Provider words/models are configured at Frontend creation, not by this API. */
hap_status_t hap_voice_input_set_enabled(hap_voice_input_t *, uint32_t enabled);
/* A one-time continuation for the latest completed turn. Owner calls only
 * after its question has really drained. 1..8000ms; duplicate calls do not
 * extend a window. Neither this nor a wake event stops playback. */
hap_status_t hap_voice_input_followup(hap_voice_input_t *, uint64_t completed_turn_id, uint32_t timeout_ms);
hap_status_t hap_voice_input_get_status(hap_voice_input_t *, hap_voice_input_status_t *);
/* Copies only authorized utterance PCM (mono 16k S16_LE). out_turn_id identifies
 * every copied chunk. Buffered audio is bounded to one second; overflow fails
 * the turn and closes authorization, never silently drops utterance samples.
 * WOULD_BLOCK means no data; no pre-wake PCM is ever returned. Consuming data
 * does not mean it was sent to a cloud service. stop/destroy may not race this
 * call. A new wake is held off until the previous turn's data is consumed.
 * The owner must independently authenticate/classify the completed turn before
 * treating it as a business interaction or interrupting a playback request. */
hap_status_t hap_voice_input_read(hap_voice_input_t *, uint8_t *, uint32_t capacity,
                                 hap_audio_frame_t *, uint64_t *out_turn_id);
#ifdef __cplusplus
}
#endif
#endif
