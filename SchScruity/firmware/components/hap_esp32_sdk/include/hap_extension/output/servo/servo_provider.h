/*
 * Servo Provider SPI —— Extension 层：可替换单轴旋转位置硬件后端。
 */
#ifndef HAP_EXTENSION_OUTPUT_SERVO_PROVIDER_H
#define HAP_EXTENSION_OUTPUT_SERVO_PROVIDER_H

#include <stddef.h>
#include <stdint.h>

#include <hap/error.h>
#include <hap/output/servo/servo.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_SERVO_PROVIDER_OPS_VERSION UINT32_C(3)
#define HAP_SERVO_PROVIDER_CONFIG_VERSION UINT32_C(1)
#define HAP_SERVO_PROVIDER_ID_MAX_BYTES UINT32_C(95)

/*
 * Framework 串行化同一实例的命令；多个实例共享物理总线时由 Provider Backend
 * 负责跨实例互斥。命令返回后不得继续本次软件硬件写序列。
 * read_position 与 hold 分别仅在声明对应能力时存在；release 始终必须实现。
 */
typedef struct {
  uint32_t size;
  uint32_t version;
  hap_status_t (*start)(void *provider_context);
  hap_status_t (*activate)(void *provider_context);
  hap_status_t (*write_position)(void *provider_context,
                                 int32_t position_mdeg,
                                 uint32_t timeout_ms);
  hap_status_t (*read_position)(void *provider_context,
                                int32_t *out_position_mdeg,
                                uint32_t timeout_ms);
  hap_status_t (*hold)(void *provider_context, uint32_t timeout_ms);
  hap_status_t (*release)(void *provider_context, uint32_t timeout_ms);
  hap_status_t (*quiesce)(void *provider_context);
  hap_status_t (*stop)(void *provider_context);
  hap_status_t (*destroy)(void *provider_context);
  /* V2: 必须与 MOTION_SPEED 能力成对声明。真实传递运动参数到硬件，
   * 不支持的数值必须在硬件 I/O 前返回 INVALID_ARGUMENT，且不得改变硬件状态；
   * Facade 不为该拒绝锁存 FAULT。I/O 失败或写入结果不确定时必须返回对应
   * I/O/超时错误，不得映射为 INVALID_ARGUMENT。不得改用延时假装速度控制。
   * 可将平均角速度转换为硬件运动时间，需用当前真实反馈计算距离。
   * 多事务实现必须共享单调截止时间；每次新事务前检查剩余预算，
   * 耗尽不得继续发目标或 Torque。已确认硬件写入不能声称回滚。
   * 不能保留 motion 指针。初始化宏默认此项为 NULL，声明 MOTION_SPEED 时须显式设置。 */
  hap_status_t (*move)(void *provider_context, int32_t position_mdeg,
                       const hap_servo_motion_t *motion, uint32_t timeout_ms);
  /* V3: paired with LOAD_FEEDBACK. Signed normalized effort, not torque. */
  hap_status_t (*read_load)(void *provider_context, int32_t *out_load_permille,
                            uint32_t timeout_ms);
  /* Optional bounded stop override for a board/platform power cutoff.
   * Serialized with this axis's I/O. Without it, Framework uses release.
   * Shared rails must be coordinated by Composition; errors are propagated.
   * No automatic power restoration; recover requires release to succeed. */
  hap_status_t (*emergency_stop)(void *provider_context, uint32_t timeout_ms);
} hap_servo_provider_ops_t;

#define HAP_SERVO_PROVIDER_OPS_INITIALIZER(                                   \
    start_, activate_, write_position_, read_position_, hold_, release_,      \
    quiesce_, stop_, destroy_)                                                \
  {(uint32_t)sizeof(hap_servo_provider_ops_t),                                \
   HAP_SERVO_PROVIDER_OPS_VERSION, (start_), (activate_), (write_position_),  \
   (read_position_), (hold_), (release_), (quiesce_), (stop_), (destroy_), NULL, NULL, NULL}

typedef struct {
  uint32_t size;
  uint32_t version;
  /* 点分段标识只允许字母、数字、下划线和连字符；Framework 深拷贝。 */
  const char *provider_id;
  hap_servo_capabilities_t capabilities;
  hap_servo_provider_ops_t ops;
  void *provider_context;
} hap_servo_provider_config_t;

#define HAP_SERVO_PROVIDER_CONFIG_INITIALIZER(provider_id_, capabilities_,    \
                                              ops_, context_)                  \
  {(uint32_t)sizeof(hap_servo_provider_config_t),                             \
   HAP_SERVO_PROVIDER_CONFIG_VERSION, (provider_id_), (capabilities_),        \
   (ops_), (context_)}

/*
 * passive create 不初始化外设或产生运动。成功后 provider_context 由 Framework
 * 持有，并在 hap_bootstrap_servo_destroy 时调用 ops.destroy；失败时仍归工厂。
 */
hap_status_t hap_servo_provider_create(
    const hap_servo_provider_config_t *config, hap_servo_t **out_servo);

#ifdef __cplusplus
}
#endif

#endif
