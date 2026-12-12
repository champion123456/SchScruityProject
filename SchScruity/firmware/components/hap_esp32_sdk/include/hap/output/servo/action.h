/* Servo actions -- synchronous finite steps and parameterized gestures. */
#ifndef HAP_OUTPUT_SERVO_ACTION_H
#define HAP_OUTPUT_SERVO_ACTION_H

#include <stddef.h>

#include <hap/output/servo/servo.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_SERVO_ACTION_VERSION UINT32_C(1)
/* Fixed value: axis handle is borrowed; target is absolute calibrated mdeg. */
typedef struct {
  hap_servo_t *axis;
  int32_t target_mdeg;
  /* Action-only convention: speed=0 explicitly selects Provider defaults via
   * set_position. Positive speed requires MOTION_SPEED and uses move; never
   * silently falls back. Direct hap_servo_move still rejects zero speed. */
  hap_servo_motion_t motion;
} hap_servo_action_target_t;
#define HAP_SERVO_ACTION_TARGET_INITIALIZER(axis_, target_, speed_) \
  {(axis_), (target_), HAP_SERVO_MOTION_INITIALIZER(speed_)}

typedef struct {
  uint32_t size;
  uint32_t version;
  const hap_servo_action_target_t *targets;
  uint32_t target_count; /* Nonzero; an axis occurs at most once per step. */
  uint32_t dwell_ms; /* After all feedback matches; included in step timeout. */
} hap_servo_action_step_t;
#define HAP_SERVO_ACTION_STEP_INITIALIZER(targets_, count_, dwell_) \
  {(uint32_t)sizeof(hap_servo_action_step_t), HAP_SERVO_ACTION_VERSION, \
   (targets_), (count_), (dwell_)}

typedef uint32_t hap_servo_action_finish_t;
#define HAP_SERVO_ACTION_LEAVE UINT32_C(0)
#define HAP_SERVO_ACTION_HOLD UINT32_C(1)
#define HAP_SERVO_ACTION_RELEASE UINT32_C(2)

/* Optional per-axis arrival tolerance, shared by that axis's targets in all
 * steps. Values are mdeg; zero requires exact feedback. No feedback is altered. */
typedef struct {
  hap_servo_t *axis;
  uint32_t tolerance_mdeg;
} hap_servo_action_axis_tolerance_t;

#define HAP_SERVO_ACTION_CONFIG_VERSION UINT32_C(3)
typedef struct {
  uint32_t size;
  uint32_t version;
  /* timeout_ms is per whole step, including dispatch, feedback and dwell.
   * feedback_timeout_ms also bounds each move/finish command. delay and
   * cancellation follow servo.h; callbacks must not modify borrowed inputs. */
  hap_servo_wait_config_t wait;
  hap_servo_action_finish_t on_success;
  hap_servo_action_finish_t on_failure;
  /* Optional borrowed immutable array; axes must be non-NULL and unique.
   * Unlisted axes use wait.tolerance_mdeg. NULL is allowed only with count=0.
   * V1 binaries end before this field and retain the shared wait tolerance. */
  const hap_servo_action_axis_tolerance_t *axis_tolerances;
  uint32_t axis_tolerance_count;
  /* V3: zero disables obstruction detection. Otherwise require LOAD_FEEDBACK
   * on every axis: outside arrival tolerance, continuous load >= threshold AND
   * position displacement <= stall_motion_mdeg for stall_duration_ms yields
   * HAP_ERROR_PROVIDER. Threshold is effort magnitude 1..1000 permille, NOT
   * measured torque. Tune against the actual assembly; no default threshold. */
  uint32_t stall_load_permille;
  uint32_t stall_duration_ms;
  uint32_t stall_motion_mdeg;
  /* V3 default=1: cancellation, timeout, obstruction or I/O failure after an
   * attempted command stops and latches ALL axes, overriding on_failure.
   * Explicit emergency_stop always propagates to all reserved axes even if 0.
   * V1/V2 retain their explicit finish policies. */
  uint32_t stop_on_failure;
} hap_servo_action_config_t;
#define HAP_SERVO_ACTION_CONFIG_INITIALIZER(wait_) \
  {(uint32_t)sizeof(hap_servo_action_config_t), HAP_SERVO_ACTION_CONFIG_VERSION, \
   (wait_), HAP_SERVO_ACTION_LEAVE, HAP_SERVO_ACTION_LEAVE, NULL, UINT32_C(0), \
   UINT32_C(0), UINT32_C(0), UINT32_C(0), UINT32_C(1)}

typedef struct {
  uint32_t size;
  uint32_t version;
  uint32_t completed_steps;
  /* UINT32_MAX means no particular step/target (e.g. preflight/finish). */
  uint32_t failed_step;
  uint32_t failed_target;
  hap_status_t finish_status;
} hap_servo_action_result_t;
#define HAP_SERVO_ACTION_RESULT_INITIALIZER \
  {(uint32_t)sizeof(hap_servo_action_result_t), HAP_SERVO_ACTION_VERSION, \
   UINT32_C(0), UINT32_MAX, UINT32_MAX, HAP_OK}

/* Ordinary-task synchronous execution; no queue, worker task or scheduler.
 * All arrays, config, handles and callback context are borrowed, and MUST remain
 * immutable/alive until return. Reserves all referenced axes before hardware I/O;
 * competing actions/direct motion/torque/lifecycle return WOULD_BLOCK. Read-only
 * feedback is allowed. Lifecycle/destroy still require caller synchronization.
 * To replace, cancel, wait for return, recover any stopped axes, then resubmit.
 * Preflights shape, ranges and capabilities for all steps before any command.
 * Each step dispatches every target in array order, then polls every axis until
 * one feedback pass matches all targets, then dwells. UART writes/feedback are
 * sequential: neither atomic start nor simultaneous arrival is promised.
 * Unsupported feedback or explicit positive speed returns UNSUPPORTED.
 * First error/cancel/timeout stops progression. Partially dispatched moves are not rolled back; cancellation
 * alone does not stop mechanical motion in legacy V1/V2 or when stop_on_failure=0. LEAVE sends no finish command (existing
 * torque/target remains). Explicit HOLD/RELEASE attempts ALL referenced axes once,
 * including not-yet-dispatched ones, after any command was attempted. HOLD may
 * fail on a faulted axis; no implicit release fallback. Finish is not cancelled.
 * Original action error wins; finish_status separately reports first finish error.
 * Success requires real feedback at every step; dwell is not feedback monitoring.
 * Provider calls/delay can overrun budgets; no subsequent step begins afterward.
 * Accepts config V3, V2 and the original V1 layout/size (shared tolerance only).
 * result must be initialized; preflight errors perform no hardware commands. */
hap_status_t hap_servo_action_execute(
    const hap_servo_action_step_t *steps, uint32_t step_count,
    const hap_servo_action_config_t *config, hap_servo_action_result_t *result);

typedef uint32_t hap_servo_preset_t;
#define HAP_SERVO_PRESET_NOD UINT32_C(1)
#define HAP_SERVO_PRESET_SHAKE UINT32_C(2)
typedef struct {
  uint32_t size;
  uint32_t version;
  hap_servo_preset_t preset;
  hap_servo_t *axis; /* Composition selects pitch for nod, yaw for shake. */
  /* Capture once via feedback or choose an explicit reference in calibrated
   * coordinates. Reference is never persisted or resampled between repetitions. */
  int32_t reference_mdeg;
  int32_t excursion_mdeg; /* Nonzero signed amplitude; assembly maps direction. */
  uint32_t speed_mdeg_per_sec; /* 0: explicitly use Provider defaults. */
  uint32_t repetitions; /* Nonzero. */
  uint32_t dwell_ms; /* After each generated target, including reference. */
} hap_servo_preset_config_t;
#define HAP_SERVO_PRESET_CONFIG_INITIALIZER(preset_, axis_, ref_, amp_, speed_, repeats_, dwell_) \
  {(uint32_t)sizeof(hap_servo_preset_config_t), HAP_SERVO_ACTION_VERSION, \
   (preset_), (axis_), (ref_), (amp_), (speed_), (repeats_), (dwell_)}

/* Generates caller-owned steps for the SAME executor; no hardware I/O.
 * Nod: reference+excursion, reference. Shake: reference+excursion,
 * reference-excursion, reference. Each repetition returns to the fixed reference.
 * On BUFFER_TOO_SMALL, out_count gives required entries in BOTH arrays and no
 * array is modified; NULL arrays with capacity=0 query size. Other failures leave
 * arrays untouched. Generated step pointers borrow the corresponding targets
 * array (do not relocate it). Angles are range-checked, never clipped. */
hap_status_t hap_servo_action_build_preset(
    const hap_servo_preset_config_t *config,
    hap_servo_action_step_t *steps, hap_servo_action_target_t *targets,
    uint32_t capacity, uint32_t *out_count);

#ifdef __cplusplus
}
#endif
#endif
