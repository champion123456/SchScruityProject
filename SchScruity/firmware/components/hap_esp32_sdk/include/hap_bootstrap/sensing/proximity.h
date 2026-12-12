/* Proximity Bootstrap —— Composition 层：接近状态能力生命周期。 */
#ifndef HAP_BOOTSTRAP_SENSING_PROXIMITY_H
#define HAP_BOOTSTRAP_SENSING_PROXIMITY_H

#include <hap/error.h>
#include <hap/sensing/proximity.h>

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
hap_status_t hap_bootstrap_proximity_start(hap_proximity_t *proximity);
hap_status_t hap_bootstrap_proximity_activate(hap_proximity_t *proximity);
hap_status_t hap_bootstrap_proximity_quiesce(hap_proximity_t *proximity);
hap_status_t hap_bootstrap_proximity_stop(hap_proximity_t *proximity);
hap_status_t hap_bootstrap_proximity_destroy(hap_proximity_t *proximity);

#ifdef __cplusplus
}
#endif

#endif
