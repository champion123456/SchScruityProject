/*
 * Servo —— Product API 层：单轴旋转位置、反馈和安全释放。
 */
#ifndef HAP_OUTPUT_SERVO_H
#define HAP_OUTPUT_SERVO_H

#include <stdint.h>

#include <hap/error.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_SERVO_CAPABILITIES_VERSION UINT32_C(1)
#define HAP_SERVO_STATUS_VERSION UINT32_C(1)

#define HAP_SERVO_CAPABILITY_POSITION_FEEDBACK UINT32_C(1)
#define HAP_SERVO_CAPABILITY_HOLD UINT32_C(2)
#define HAP_SERVO_CAPABILITY_MOTION_SPEED UINT32_C(4)
#define HAP_SERVO_CAPABILITY_LOAD_FEEDBACK UINT32_C(8)

typedef struct hap_servo hap_servo_t;
typedef uint32_t hap_servo_mode_t;

#define HAP_SERVO_MODE_RELEASED UINT32_C(1)
#define HAP_SERVO_MODE_MOVING UINT32_C(2)
#define HAP_SERVO_MODE_HOLDING UINT32_C(3)
#define HAP_SERVO_MODE_FAULT UINT32_C(4)

typedef struct {
  uint32_t size;
  uint32_t version;
  /* 机械装配已确认的闭区间；单位为有符号 millidegree。 */
  int32_t min_position_mdeg;
  int32_t max_position_mdeg;
  uint32_t capability_flags;
} hap_servo_capabilities_t;

#define HAP_SERVO_CAPABILITIES_INITIALIZER(min_position_, max_position_,       \
                                          capability_flags_)                   \
  {(uint32_t)sizeof(hap_servo_capabilities_t),                                \
   HAP_SERVO_CAPABILITIES_VERSION, (min_position_), (max_position_),           \
   (capability_flags_)}

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_servo_mode_t mode;
  int32_t requested_position_mdeg;
  int32_t applied_position_mdeg;
  int32_t feedback_position_mdeg;
  uint32_t requested_position_valid;
  uint32_t applied_position_valid;
  uint32_t feedback_position_valid;
  hap_status_t last_status;
} hap_servo_status_t;

#define HAP_SERVO_STATUS_INITIALIZER                                          \
  {(uint32_t)sizeof(hap_servo_status_t), HAP_SERVO_STATUS_VERSION,            \
   HAP_SERVO_MODE_RELEASED, INT32_C(0), INT32_C(0), INT32_C(0),               \
   UINT32_C(0), UINT32_C(0), UINT32_C(0), HAP_OK}

/* out_capabilities 必须先使用 HAP_SERVO_CAPABILITIES_INITIALIZER 初始化。 */
hap_status_t hap_servo_get_capabilities(
    const hap_servo_t *servo, hap_servo_capabilities_t *out_capabilities);

/*
 * 以下命令只能从普通任务调用；timeout_ms 必须为 1～UINT32_MAX-1。
 * 成功表示本次硬件写入或读取已结束，不表示机械运动已经到达目标。
 * 越过实例安全范围的目标返回 INVALID_ARGUMENT，不静默裁剪。
 */
hap_status_t hap_servo_set_position(hap_servo_t *servo,
                                    int32_t position_mdeg,
                                    uint32_t timeout_ms);

#define HAP_SERVO_MOTION_VERSION UINT32_C(1)
typedef struct {
  uint32_t size;
  uint32_t version;
  /* 正的标称平均角速度，millidegree/second。Provider 可使用硬件运动时间
   * 控制实现；不保证瞬时恒速、加速度曲线或负载下实际速度。不得静默忽略。 */
  uint32_t speed_mdeg_per_sec;
} hap_servo_motion_t;
#define HAP_SERVO_MOTION_INITIALIZER(speed_) \
  {(uint32_t)sizeof(hap_servo_motion_t), HAP_SERVO_MOTION_VERSION, (speed_)}

/* 绝对校准坐标目标。未声明 MOTION_SPEED 返回 UNSUPPORTED；
 * set_position 使用 Provider 创建时默认参数。参数只借用至返回。
 * 成功仍仅表示硬件命令完成，须另行确认到位；超出 Provider 可表达范围
 * 在硬件 I/O 前返回 INVALID_ARGUMENT，不退回默认速度，也不锁存 FAULT；
 * 可直接使用合法参数重试。其余生命周期/故障语义同 set_position。 */
hap_status_t hap_servo_move(hap_servo_t *servo, int32_t position_mdeg,
                            const hap_servo_motion_t *motion,
                            uint32_t timeout_ms);

/* 无位置反馈能力时返回 UNSUPPORTED；成功时返回实际读取的位置。 */
hap_status_t hap_servo_get_position(hap_servo_t *servo,
                                    int32_t *out_position_mdeg,
                                    uint32_t timeout_ms);

/* 单次真实反馈判定；容差非负，输出仅在成功时写入 0/1。
 * HAP_OK + 0 表示尚未到位；反馈错误沿用 get_position 的故障锁存语义。 */
hap_status_t hap_servo_is_at_position(hap_servo_t *servo,
                                      int32_t target_mdeg,
                                      uint32_t tolerance_mdeg,
                                      uint32_t timeout_ms,
                                      uint32_t *out_at_position);

#define HAP_SERVO_WAIT_CONFIG_VERSION UINT32_C(1)
/* Composition 提供普通任务延时；同步等待至少 delay_ms，不得忙等。
 * context 在整个 wait 调用期间借用。失败直接结束等待。 */
typedef hap_status_t (*hap_servo_wait_delay_fn)(void *context,
                                               uint32_t delay_ms);
/* 可选；非阻塞查询，非零表示取消。跨任务状态由调用者同步。
 * 回调不得重入该轴 API（可能在命令锁内调用）。 */
typedef uint32_t (*hap_servo_wait_cancel_fn)(void *context);

typedef struct {
  uint32_t size;
  uint32_t version;
  uint32_t tolerance_mdeg;
  /* 三个时间值均为 1..UINT32_MAX-1。feedback_timeout_ms 限制单次
   * 反馈 I/O；每次锁等待、I/O 和 delay 都使用剩余总预算裁剪，
   * 不足 1ms 向上取整。最终以单调时钟确认是否在总时限内。 */
  uint32_t timeout_ms;
  uint32_t poll_interval_ms;
  uint32_t feedback_timeout_ms;
  hap_servo_wait_delay_fn delay;
  hap_servo_wait_cancel_fn cancel_requested;
  void *context;
} hap_servo_wait_config_t;

#define HAP_SERVO_WAIT_CONFIG_INITIALIZER(tolerance_, timeout_, poll_, io_, delay_, cancel_, context_) \
  {(uint32_t)sizeof(hap_servo_wait_config_t), HAP_SERVO_WAIT_CONFIG_VERSION, \
   (tolerance_), (timeout_), (poll_), (io_), (delay_), (cancel_), (context_)}

/* 同步观察固定目标，不发送运动命令。调用者先 set_position 并检查结果。
 * 首次反馈在延时前读取；只有时限内真实反馈落入容差才返回 HAP_OK。
 * 无反馈返回 UNSUPPORTED。总时限耗尽返回 TIMEOUT，不锁存硬件故障；
 * 反馈失败原样返回并沿用 get_position 故障语义，不自动重试。
 * 在每次 I/O 前后、延时后查询取消；CANCELLED 不停止运动或释放扭矩。
 * I/O、延时及调度延迟决定取消响应时间；不能强制中断 Provider。
 * 不修改 mode 为 HOLDING；瞬时到位不保证静止或未来保持到位。
 * wait 期间调用者须串行化同轴运动/生命周期（含 destroy）；可用取消
 * 回调退出后再 release/quiesce。配置和 context 必须存活至返回。 */
hap_status_t hap_servo_wait_for_position(
    hap_servo_t *servo, int32_t target_mdeg,
    const hap_servo_wait_config_t *config);

/* 无保持能力时返回 UNSUPPORTED；保持位置由具体 Provider 确认。 */
hap_status_t hap_servo_hold(hap_servo_t *servo, uint32_t timeout_ms);

/*
 * 关闭该轴主动扭矩；不承诺继续保持位置，也不等于切断共享电源轨。
 * 故障状态下仍可尝试 release；成功后清除故障锁存但不重放旧目标。
 */
hap_status_t hap_servo_release(hap_servo_t *servo, uint32_t timeout_ms);

/* Signed normalized effort, -1000..1000 permille; not calibrated torque.
 * Unsupported providers return UNSUPPORTED. Output changes only on success. */
hap_status_t hap_servo_get_load(hap_servo_t *servo, int32_t *out_load_permille,
                               uint32_t timeout_ms);

/* Ordinary-task software stop: latch before waiting for current bounded I/O,
 * then disable torque (or invoke the Provider's emergency_stop override).
 * New movement is rejected immediately; in-flight I/O cannot be interrupted.
 * A timeout/error means physical stop is NOT confirmed; latch remains set.
 * release, lifecycle restart and action finish do not clear this latch.
 * Caller must stop every axis sharing a mechanism. Not an ISR/hardware E-stop. */
hap_status_t hap_servo_emergency_stop(hap_servo_t *servo, uint32_t timeout_ms);

/* Explicit recovery after action execution returns and the cause is removed.
 * Confirms torque release before clearing the latch; never replays a target.
 * An active action reservation returns WOULD_BLOCK. If an external power-cut
 * callback was used, Composition must restore the hardware first. */
hap_status_t hap_servo_recover(hap_servo_t *servo, uint32_t timeout_ms);

/* 无硬件 I/O 的线程安全快照；out_status 先使用 HAP_SERVO_STATUS_INITIALIZER。 */
hap_status_t hap_servo_get_status(const hap_servo_t *servo,
                                  hap_servo_status_t *out_status);

#ifdef __cplusplus
}
#endif

#endif
