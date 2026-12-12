#ifndef HAP_BOOTSTRAP_INPUT_BUTTON_GESTURE_H
#define HAP_BOOTSTRAP_INPUT_BUTTON_GESTURE_H

/*
 * ButtonGesture 的统一生命周期接口，只供 Bootstrap/Composition 使用。
 *
 * Provider 专属的 create 函数负责产生同一种 hap_button_gesture_t 句柄；从
 * create 成功以后，Composition 不再区分 Standard、Espressif 或用户自定义
 * Provider，而是只通过本文件管理生命周期。
 */

#include <hap/error.h>
#include <hap/input/button/gesture.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * 生命周期被拆成 start/activate 和 quiesce/stop 两段，是为了安全接入会从
 * 厂商任务异步回调的 Provider：
 *
 *   start     准备内部状态，此时禁止产生事件；
 *   Runtime start；
 *   activate  打开 GPIO、厂商回调等真实事件源；
 *
 *   quiesce   关闭真实事件源，并保证返回后不再提交新工作；
 *   Runtime stop，排空此前已接收的工作并形成回调屏障；
 *   stop      在屏障后清理手势状态和平台资源。
 *
 * start 支持 CREATED/STOPPED -> STARTED；stop 成功后可以再次 start。
 * destroy 只接受 CREATED 或 STOPPED 状态。
 */
hap_status_t hap_bootstrap_button_gesture_start(
    hap_button_gesture_t *gesture);
hap_status_t hap_bootstrap_button_gesture_activate(
    hap_button_gesture_t *gesture);
hap_status_t hap_bootstrap_button_gesture_quiesce(
    hap_button_gesture_t *gesture);
hap_status_t hap_bootstrap_button_gesture_stop(
    hap_button_gesture_t *gesture);
hap_status_t hap_bootstrap_button_gesture_destroy(
    hap_button_gesture_t *gesture);

#ifdef __cplusplus
}
#endif

#endif
