/* RTC Bootstrap —— Composition 层：日历时钟生命周期。 */
#ifndef HAP_BOOTSTRAP_RTC_H
#define HAP_BOOTSTRAP_RTC_H

#include <hap/rtc.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Owner 串行执行生命周期：passive create -> start -> get/set -> stop -> destroy。
 * start 成功开放读写；start 失败保持被动，可以重试。已 start 时再次 start
 * 返回 INVALID_STATE；stop 成功后可再次 start。不创建 Framework 后台任务。
 */
hap_status_t hap_bootstrap_rtc_start(hap_rtc_t *rtc);

/*
 * 与公共读写通过同一实例锁串行；等待在途 Provider 调用结束后关闭读写入口，
 * 再调用 Provider stop。成功返回后不会再进入 Provider read/write。
 * 已停止/尚未启动时幂等成功。stop 失败后入口保持关闭，只能重试 stop；
 * stop 成功才可再次 start 或 destroy。Owner 应先停止新产品请求以免等待饥饿。
 */
hap_status_t hap_bootstrap_rtc_stop(hap_rtc_t *rtc);

/*
 * 仅可销毁被动或 stop 成功后的对象。Owner 必须先保证其他调用及等待者全部
 * 退出，并且不再有并发进入者；生命周期调用彼此也不得并发。
 * Provider destroy 失败时保留对象与 context，但进入永久关闭状态，此后只能
 * 对同一对象重试 destroy；成功后消费对象，原指针不可再用。
 */
hap_status_t hap_bootstrap_rtc_destroy(hap_rtc_t *rtc);

#ifdef __cplusplus
}
#endif
#endif
