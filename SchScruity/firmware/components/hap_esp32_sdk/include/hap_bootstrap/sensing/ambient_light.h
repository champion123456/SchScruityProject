/* Ambient Light Bootstrap —— Composition 层：环境照度能力生命周期。 */
#ifndef HAP_BOOTSTRAP_SENSING_AMBIENT_LIGHT_H
#define HAP_BOOTSTRAP_SENSING_AMBIENT_LIGHT_H

#include <hap/error.h>
#include <hap/sensing/ambient_light.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Composition Owner 串行执行 start -> activate -> quiesce -> stop -> destroy。
 * create 保持被动；start 失败后仍可安全重试。quiesce 先关闭新 read 入口，再要求
 * Provider 取消阻塞 read，并等待已经开始的公共 read（含等待串行锁者）全部退出。
 * quiesce 失败后读取入口仍保持关闭，只能重试 quiesce，不能 read 或 stop。
 * stop 成功是硬件访问屏障；STOPPED 实例可以再次 start。
 * destroy 的 Provider 回调失败时 Facade、context 和所有权保留，但对象进入关闭
 * 状态，此后只能用同一 Facade 重试 destroy；回调成功即完成不可逆销毁提交，
 * Facade 不再可用。
 */
hap_status_t hap_bootstrap_ambient_light_start(
    hap_ambient_light_t *ambient_light);
hap_status_t hap_bootstrap_ambient_light_activate(
    hap_ambient_light_t *ambient_light);
hap_status_t hap_bootstrap_ambient_light_quiesce(
    hap_ambient_light_t *ambient_light);
hap_status_t hap_bootstrap_ambient_light_stop(
    hap_ambient_light_t *ambient_light);
hap_status_t hap_bootstrap_ambient_light_destroy(
    hap_ambient_light_t *ambient_light);

#ifdef __cplusplus
}
#endif

#endif
