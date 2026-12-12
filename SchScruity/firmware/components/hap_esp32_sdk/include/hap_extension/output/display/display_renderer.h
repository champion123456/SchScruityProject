#ifndef HAP_EXTENSION_OUTPUT_DISPLAY_RENDERER_H
#define HAP_EXTENSION_OUTPUT_DISPLAY_RENDERER_H

#include <stdint.h>

#include <hap/error.h>
#include <hap/output/display/display.h>
#include <hap_extension/output/display/display_device_provider.h>
#include <hap_extension/output/display/render_target.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_DISPLAY_RENDERER_OPS_VERSION UINT32_C(4)
#define HAP_DISPLAY_RENDERER_CONFIG_VERSION UINT32_C(4)
#define HAP_DISPLAY_RENDERER_ID_MAX_BYTES UINT32_C(95)

typedef struct hap_display_renderer hap_display_renderer_t;

/*
 * Framework owns the Device lifecycle. Backend start borrows only a Target;
 * activate starts the rendering engine, never physical output. set_running
 * pauses/resumes autonomous refresh and animation time. quiesce closes backend
 * callbacks and completes outstanding work; stop releases buffers and is retryable
 * after a partial start/stop failure. reset_scene invalidates Scene/phase after
 * a render failure, while paused; the next present must repaint completely.
 * All control callbacks are serialized; an asynchronous worker may submit via
 * Target while active. Synchronous present is advertised only when present +
 * wait_idle guarantees that the complete Scene has reached the Device.
 * Other backends must implement wait_presented(revision): success confirms a
 * complete frame of that exact revision, including all pixel completions.
 * Generic Target idleness or an animation-object event is not that barrier.
 * present also accepts Scenes while paused; it may run workers for the first
 * frame. Framework applies the requested running state after the barrier.
 * present borrows Scene only for the callback; asynchronous backends copy what
 * their workers need. wait_presented failure invalidates Scene/animation state.
 * Every callback with timeout_ms returns within that finite budget. Timeout
 * does not imply cancellation or completion: outstanding work may retain only
 * resources it owns or borrows under an explicit completion barrier. In
 * particular, present's Scene borrow still ends when present returns; any
 * later use requires an owned copy. Late completion cannot establish ready
 * for a failed revision or access released caller arguments.
 * Quiesce/stop are retryable barriers. Successful quiesce guarantees no further
 * submissions/callbacks and completion of outstanding access to the Target.
 * Buffers/context may be released only after all their accesses and borrows
 * have ended; a failed barrier preserves them for a subsequent retry.
 */
typedef struct {
  uint32_t size;
  uint32_t version;
  hap_status_t (*get_capabilities)(
      void *renderer_context,
      hap_display_capabilities_t *out_capabilities);
  hap_status_t (*start)(void *renderer_context, hap_display_render_target_t *target);
  hap_status_t (*activate)(void *renderer_context, uint32_t timeout_ms);
  hap_status_t (*present)(void *renderer_context,
                          const hap_display_scene_t *scene,
                          uint64_t revision, uint32_t timeout_ms,
                          uint32_t *out_next_present_ms);
  hap_status_t (*set_running)(void *renderer_context, uint32_t enabled,
                            uint32_t timeout_ms);
  hap_status_t (*wait_idle)(void *renderer_context, uint32_t timeout_ms);
  hap_status_t (*quiesce)(void *renderer_context, uint32_t timeout_ms);
  hap_status_t (*stop)(void *renderer_context);
  hap_status_t (*destroy)(void *renderer_context);
  hap_status_t (*reset_scene)(void *renderer_context, uint32_t timeout_ms);
  hap_status_t (*wait_presented)(void *renderer_context, uint64_t revision,
                                 uint32_t timeout_ms);
} hap_display_renderer_ops_t;

#define HAP_DISPLAY_RENDERER_OPS_INITIALIZER(                                 \
    capabilities_, start_, activate_, present_, set_running_, wait_idle_,       \
    quiesce_, stop_, destroy_, reset_scene_, wait_presented_)                                                \
  {(uint32_t)sizeof(hap_display_renderer_ops_t),                              \
   HAP_DISPLAY_RENDERER_OPS_VERSION, (capabilities_), (start_), (activate_),  \
   (present_), (set_running_), (wait_idle_), (quiesce_), (stop_), (destroy_), \
   (reset_scene_), (wait_presented_)}

typedef struct {
  uint32_t size;
  uint32_t version;
  const char *renderer_id;
  hap_display_renderer_ops_t ops;
  void *renderer_context;
  hap_display_device_provider_t *device_provider; /* Framework takes ownership on success. */
} hap_display_renderer_config_t;

#define HAP_DISPLAY_RENDERER_CONFIG_INITIALIZER(renderer_id_, ops_, context_) \
  {(uint32_t)sizeof(hap_display_renderer_config_t),                           \
   HAP_DISPLAY_RENDERER_CONFIG_VERSION, (renderer_id_), (ops_), (context_), NULL}

hap_status_t hap_display_renderer_create(
    const hap_display_renderer_config_t *config,
    hap_display_renderer_t **out_renderer);
hap_status_t hap_display_renderer_get_capabilities(
    const hap_display_renderer_t *renderer,
    hap_display_capabilities_t *out_capabilities);
hap_status_t hap_display_renderer_start(hap_display_renderer_t *renderer);
hap_status_t hap_display_renderer_activate(hap_display_renderer_t *renderer,
                                            uint32_t timeout_ms);
hap_status_t hap_display_renderer_present(
    hap_display_renderer_t *renderer, const hap_display_scene_t *scene,
    uint64_t revision, uint32_t timeout_ms, uint32_t *out_next_present_ms);
hap_status_t hap_display_renderer_set_power(hap_display_renderer_t *renderer,
                                            uint32_t enabled,
                                            uint32_t timeout_ms);
hap_status_t hap_display_renderer_wait_idle(hap_display_renderer_t *renderer,
                                            uint32_t timeout_ms);
hap_status_t hap_display_renderer_quiesce(hap_display_renderer_t *renderer,
                                          uint32_t timeout_ms);
hap_status_t hap_display_renderer_stop(hap_display_renderer_t *renderer);
hap_status_t hap_display_renderer_destroy(hap_display_renderer_t *renderer);

#ifdef __cplusplus
}
#endif

#endif
