/*
 * Servo Bootstrap —— Composition 层：单轴旋转能力生命周期。
 */
#ifndef HAP_BOOTSTRAP_OUTPUT_SERVO_H
#define HAP_BOOTSTRAP_OUTPUT_SERVO_H

#include <hap/error.h>
#include <hap/output/servo/servo.h>
#include <hap/settings.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Composition Owner 串行执行 start -> activate -> quiesce -> stop -> destroy。
 * create 和 activate 不得自动回 Home；quiesce 成功后不得继续访问物理轴。
 */
hap_status_t hap_bootstrap_servo_start(hap_servo_t *servo);
hap_status_t hap_bootstrap_servo_activate(hap_servo_t *servo);
hap_status_t hap_bootstrap_servo_quiesce(hap_servo_t *servo);
hap_status_t hap_bootstrap_servo_stop(hap_servo_t *servo);
hap_status_t hap_bootstrap_servo_destroy(hap_servo_t *servo);

/* 单轴原始零点的同步持久化。Composition 分配稳定 Setting ID，并负责
 * 机械采集和安全范围。Store 必须 STARTED；不持有 Store，不执行硬件 I/O。
 * 编码固定为 8 字节：ASCII "SVC"、版本 1、int32 原始零点的 little-endian
 * 二进制补码。禁止复用已有其他编码的 ID；不添加双轴事务或 CRC 要求。
 * load 成功才更新 out_zero_position_raw。NOT_FOUND 明确表示未校准；
 * 不默认以 0 代替。未知版本返回 UNSUPPORTED，错误长度/标记返回 IO。
 * save 原样保留 Settings 的 COMMIT_UNKNOWN：必须恢复并读回后再应用，
 * 不推断成功或回滚，不自动擦除、重试或迁移旧记录。 */
hap_status_t hap_bootstrap_servo_calibration_load(
    hap_settings_store_t *store, hap_setting_id_t setting_id,
    int32_t *out_zero_position_raw);
hap_status_t hap_bootstrap_servo_calibration_save(
    hap_settings_store_t *store, hap_setting_id_t setting_id,
    int32_t zero_position_raw);

#ifdef __cplusplus
}
#endif

#endif
