#ifndef HAP_BOOTSTRAP_VOICE_INPUT_H
#define HAP_BOOTSTRAP_VOICE_INPUT_H
#include <hap/voice/input.h>
#include <hap_extension/voice/frontend.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct {
  uint32_t size, version;
  hap_voice_frontend_t *frontend;
  uint32_t worker_stack_bytes, initially_enabled;
  uint32_t wake_window_ms, tail_silence_ms, utterance_limit_ms, preroll_ms;
} hap_voice_input_config_t;
#define HAP_VOICE_INPUT_CONFIG_INITIALIZER(frontend_) \
  {sizeof(hap_voice_input_config_t),1,(frontend_),0,1,5000,800,30000,300}
/* Passive create takes Frontend ownership on success. Bounded 1s output ring
 * and <=300ms authorized preroll. No mic/worker until start. start allocates
 * one worker and returns in STARTING/DISABLED; get_status reports readiness.
 * Initializing a Frontend never opens an upload window. Repeated wake events
 * while WAITING/SPEECH cannot extend authorization. Silence without post-wake
 * speech closes the window without producing PCM. Only the first bounded
 * utterance is returned; another requires a new wake or explicit followup.
 * stop requires finite timeout_ms (1..UINT32_MAX-1), closes authorization at
 * admission, waits for the Frontend/worker exit barrier then releases runtime
 * allocations. Lock waits, Frontend stop and worker join share one deadline;
 * every new stop callback receives the remaining caller budget. An earlier
 * in-flight callback keeps its original bounded budget and its resources are
 * retained if the caller times out before it finishes. Failed cleanup returns
 * its result for explicit retry instead of waiting forever for worker exit.
 * Native stop failure remains QUIESCING and preserves resources
 * for an explicit stop retry, never force-deletes a blocked provider task.
 * Lifecycle is owner serialized. Successful stop allows start. destroy accepts
 * only CREATED/STOPPED and becomes permanently closed on its first attempt;
 * a failure preserves the object solely for destroy retry. */
hap_status_t hap_bootstrap_voice_input_create(const hap_voice_input_config_t *, hap_voice_input_t **);
hap_status_t hap_bootstrap_voice_input_start(hap_voice_input_t *);
hap_status_t hap_bootstrap_voice_input_stop(hap_voice_input_t *, uint32_t timeout_ms);
hap_status_t hap_bootstrap_voice_input_destroy(hap_voice_input_t *);
#ifdef __cplusplus
}
#endif
#endif
