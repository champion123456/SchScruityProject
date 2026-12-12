/*
 * ESP32 SCS Servo —— 平台 Bootstrap 层：共享 UART 与独立旋转位置轴。
 */
#ifndef HAP_ESP32_BOOTSTRAP_OUTPUT_SCS_SERVO_H
#define HAP_ESP32_BOOTSTRAP_OUTPUT_SCS_SERVO_H

#include <stdint.h>

#include <hap/error.h>
#include <hap/output/servo/servo.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_ESP32_SCS_SERVO_BUS_CONFIG_VERSION UINT32_C(1)
#define HAP_ESP32_SCS_SERVO_CONFIG_VERSION UINT32_C(1)

typedef struct hap_esp32_scs_servo_bus hap_esp32_scs_servo_bus_t;

typedef struct {
  uint32_t size;
  uint32_t version;
  int32_t uart_port;
  int32_t tx_gpio_num;
  int32_t rx_gpio_num;
  uint32_t baud_rate;
  uint32_t rx_buffer_size_bytes;
  uint32_t tx_buffer_size_bytes;
  /* 单次串口响应与生命周期释放的有限等待上限。 */
  uint32_t response_timeout_ms;
} hap_esp32_scs_servo_bus_config_t;

#define HAP_ESP32_SCS_SERVO_BUS_CONFIG_INITIALIZER(                           \
    uart_port_, tx_gpio_, rx_gpio_, baud_rate_)                               \
  {(uint32_t)sizeof(hap_esp32_scs_servo_bus_config_t),                        \
   HAP_ESP32_SCS_SERVO_BUS_CONFIG_VERSION, (uart_port_), (tx_gpio_),          \
   (rx_gpio_), (baud_rate_), UINT32_C(256), UINT32_C(256), UINT32_C(20)}

typedef struct {
  uint32_t size;
  uint32_t version;
  const char *provider_id;
  /* 总线内唯一；1～253，广播 ID 254 不允许作为可控轴。 */
  uint32_t servo_id;
  int32_t min_position_mdeg;
  int32_t max_position_mdeg;
  /* raw = zero_raw + position_mdeg * scale_numerator / scale_denominator。 */
  int32_t zero_position_raw;
  int32_t min_position_raw;
  int32_t max_position_raw;
  uint32_t scale_numerator;
  uint32_t scale_denominator;
  /* 由 Board 实测确认的 SCS Goal Time/Speed 原生寄存器值。 */
  uint32_t move_time_units;
  uint32_t move_speed_units;
} hap_esp32_scs_servo_config_t;

#define HAP_ESP32_SCS_SERVO_CONFIG_INITIALIZER(                               \
    provider_id_, servo_id_, min_mdeg_, max_mdeg_, zero_raw_, min_raw_,       \
    max_raw_, scale_numerator_, scale_denominator_)                           \
  {(uint32_t)sizeof(hap_esp32_scs_servo_config_t),                            \
   HAP_ESP32_SCS_SERVO_CONFIG_VERSION, (provider_id_), (servo_id_),           \
   (min_mdeg_), (max_mdeg_), (zero_raw_), (min_raw_), (max_raw_),             \
   (scale_numerator_), (scale_denominator_), UINT32_C(20), UINT32_C(0)}

/*
 * create 被动分配对象；start 独占并初始化一个 UART；stop 仅在所有轴停止后
 * 释放 UART；destroy 要求 bus 已停止且所有借用该 bus 的轴均已销毁。
 */
hap_status_t hap_esp32_bootstrap_scs_servo_bus_create(
    const hap_esp32_scs_servo_bus_config_t *config,
    hap_esp32_scs_servo_bus_t **out_bus);
hap_status_t hap_esp32_bootstrap_scs_servo_bus_start(
    hap_esp32_scs_servo_bus_t *bus);
hap_status_t hap_esp32_bootstrap_scs_servo_bus_stop(
    hap_esp32_scs_servo_bus_t *bus);
hap_status_t hap_esp32_bootstrap_scs_servo_bus_destroy(
    hap_esp32_scs_servo_bus_t *bus);

/* Optional shared-rail emergency cutoff. Bind while the bus is stopped and
 * before creating axes; callback/context are borrowed until bus destruction.
 * The existing board power Owner must perform the bounded cutoff, without
 * reentering this bus or servo APIs. May be called for each stopped axis and
 * must be idempotent/thread-safe. Composition stops/latches every axis sharing
 * that rail and restores power explicitly before recover. NULL disables it.
 * When configured, emergency_stop uses this callback instead of UART torque
 * release, so broken UART does not prevent attempting the power cutoff. */
typedef hap_status_t (*hap_esp32_scs_servo_power_off_fn)(void *context,
                                                       uint32_t timeout_ms);
hap_status_t hap_esp32_bootstrap_scs_servo_bus_set_emergency_power_off(
    hap_esp32_scs_servo_bus_t *bus, hap_esp32_scs_servo_power_off_fn power_off,
    void *context);

/* 首次校准的原始位置读取，不需要创建轴或提供已有零点。
 * bus 必须 STARTED；servo_id 为 1～253；timeout_ms 为 1～UINT32_MAX-1。
 * 复用 bus 的串行事务与有限截止时间，只读 PRESENT_POSITION 寄存器；
 * 不发送目标、切换 Torque 或自动寻找机械中位。返回 SCS0009 的原始位置步数，
 * 成功才写 out_position_raw。装配者确认中位后采集，Composition 校验物理范围，
 * 再应用并保存。校准期间由同一 Owner 停止动作提交，避免读数随运动改变。
 * 物理电源与人工定位过程由板级接入管理；本函数不改变轴的校准或故障状态。 */
hap_status_t hap_esp32_bootstrap_scs_servo_read_position_raw(
    hap_esp32_scs_servo_bus_t *bus, uint32_t servo_id,
    int32_t *out_position_raw, uint32_t timeout_ms);

/* 在 create 前将已加载/人工确认的零点应用到配置，不访问硬件或存储。
 * 校验整个配置及换算后的两端安全范围；失败时 config 不变。
 * 已创建轴复制了原配置，必须由 Composition 安全停止、销毁后重新创建，
 * 不允许借此在运动中改变坐标系。原始零点可来自 Settings 或既有设备存储。 */
hap_status_t hap_esp32_bootstrap_scs_servo_apply_calibration(
    hap_esp32_scs_servo_config_t *config, int32_t zero_position_raw);

/*
 * 一个 bus 支持多个不同 ID 的独立 hap_servo_t；bus 必须先 start 才能 start 轴。
 * SCS0009 反馈使用大端位置寄存器；不切换 PWM/连续旋转模式；VM_EN 仅由显式绑定的断电回调控制。
 * 声明 MOTION_SPEED：正速度按轴配置 scale_numerator/scale_denominator
 * 转为位置步数/秒，向下取整写入 Goal Speed；Goal Time 写 0。换算结果须为
 * 1..65535（寄存器编码范围，不代表机械可达速度），否则 INVALID_ARGUMENT。
 * 不将过低正速度变为硬件默认速度；量化误差小于一个位置步/秒。
 * 实际速度受电源/负载/舵机上限影响；运动完成仍以位置反馈判定。
 * Goal 和 Torque 共用单调截止时间，耗尽不再发新事务；Goal 已确认后的
 * 超时不代表硬件目标回滚。set_position 使用创建时的原生参数，
 * 动作 speed=0 明确选择该默认入口。
 */
hap_status_t hap_esp32_bootstrap_scs_servo_create(
    hap_esp32_scs_servo_bus_t *bus,
    const hap_esp32_scs_servo_config_t *config, hap_servo_t **out_servo);

#ifdef __cplusplus
}
#endif

#endif
