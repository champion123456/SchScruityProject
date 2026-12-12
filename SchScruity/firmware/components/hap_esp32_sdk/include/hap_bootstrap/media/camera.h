/* Camera Bootstrap —— Composition 层：Camera 生命周期。 */
#ifndef HAP_BOOTSTRAP_MEDIA_CAMERA_H
#define HAP_BOOTSTRAP_MEDIA_CAMERA_H

#include <stdint.h>

#include <hap/error.h>
#include <hap/media/camera.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Composition Owner 串行执行 start -> activate -> quiesce -> stop -> destroy。
 * create 保持被动；ACTIVE 仅表示允许 Product 发起 Capture，不会自动采集。
 * quiesce 会关闭新入口并以有限 timeout 停止 Capture、等待 Lease、形成 Provider
 * 屏障。进入 quiesce 后若清理失败，对象仍有效且入口保持关闭，可重试；成功前
 * 不可 stop/destroy。STOPPED 可以再次 start。
 */
hap_status_t hap_bootstrap_camera_start(hap_camera_t *camera);
hap_status_t hap_bootstrap_camera_activate(hap_camera_t *camera);
hap_status_t hap_bootstrap_camera_quiesce(
    hap_camera_t *camera, uint32_t timeout_ms);
hap_status_t hap_bootstrap_camera_stop(hap_camera_t *camera);
hap_status_t hap_bootstrap_camera_destroy(hap_camera_t *camera);

#ifdef __cplusplus
}
#endif

#endif
