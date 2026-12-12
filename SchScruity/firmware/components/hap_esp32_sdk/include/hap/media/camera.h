/* Camera —— Product API 层：平台无关的图像帧采集能力。 */
#ifndef HAP_MEDIA_CAMERA_H
#define HAP_MEDIA_CAMERA_H

#include <stddef.h>
#include <stdint.h>

#include <hap/error.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_CAMERA_CAPABILITIES_VERSION UINT32_C(1)
#define HAP_CAMERA_PROFILE_VERSION UINT32_C(1)
#define HAP_CAMERA_CAPTURE_CONFIG_VERSION UINT32_C(1)
#define HAP_CAMERA_FRAME_VIEW_VERSION UINT32_C(1)
#define HAP_CAMERA_STATUS_VERSION UINT32_C(1)
#define HAP_CAMERA_PROFILE_MAX_COUNT UINT32_C(16)
#define HAP_CAMERA_TIMESTAMP_UNKNOWN_US UINT64_MAX

typedef struct hap_camera hap_camera_t;
typedef struct hap_camera_frame hap_camera_frame_t;

typedef uint32_t hap_camera_pixel_format_t;
#define HAP_CAMERA_PIXEL_FORMAT_JPEG UINT32_C(1)
#define HAP_CAMERA_PIXEL_FORMAT_RGB565 UINT32_C(2)

typedef uint32_t hap_camera_byte_order_t;
#define HAP_CAMERA_BYTE_ORDER_NOT_APPLICABLE UINT32_C(0)
#define HAP_CAMERA_BYTE_ORDER_LITTLE_ENDIAN UINT32_C(1)
#define HAP_CAMERA_BYTE_ORDER_BIG_ENDIAN UINT32_C(2)

typedef uint32_t hap_camera_capability_flags_t;
#define HAP_CAMERA_CAPABILITY_CONTINUOUS_CAPTURE UINT32_C(1)
#define HAP_CAMERA_CAPABILITY_PRIVACY_INDICATOR UINT32_C(2)

typedef uint32_t hap_camera_frame_flags_t;
#define HAP_CAMERA_FRAME_FLAG_NONE UINT32_C(0)
#define HAP_CAMERA_FRAME_FLAG_CORRUPTED UINT32_C(1)
#define HAP_CAMERA_FRAME_FLAG_TRUNCATED UINT32_C(2)

typedef uint32_t hap_camera_lifecycle_state_t;
#define HAP_CAMERA_LIFECYCLE_CREATED UINT32_C(1)
#define HAP_CAMERA_LIFECYCLE_STARTED UINT32_C(2)
#define HAP_CAMERA_LIFECYCLE_ACTIVE UINT32_C(3)
#define HAP_CAMERA_LIFECYCLE_QUIESCING UINT32_C(4)
#define HAP_CAMERA_LIFECYCLE_QUIESCED UINT32_C(5)
#define HAP_CAMERA_LIFECYCLE_STOPPED UINT32_C(6)
#define HAP_CAMERA_LIFECYCLE_DESTROYING UINT32_C(7)

typedef uint32_t hap_camera_capture_state_t;
#define HAP_CAMERA_CAPTURE_IDLE UINT32_C(1)
#define HAP_CAMERA_CAPTURE_STARTING UINT32_C(2)
#define HAP_CAMERA_CAPTURE_RUNNING UINT32_C(3)
#define HAP_CAMERA_CAPTURE_STOPPING UINT32_C(4)

typedef struct {
  uint32_t size;
  uint32_t version;
  uint32_t profile_count;
  uint32_t default_profile_id;
  uint32_t max_outstanding_frames;
  hap_camera_capability_flags_t flags;
} hap_camera_capabilities_t;

#define HAP_CAMERA_CAPABILITIES_INITIALIZER                                  \
  {(uint32_t)sizeof(hap_camera_capabilities_t),                              \
   HAP_CAMERA_CAPABILITIES_VERSION, UINT32_C(0), UINT32_C(0),                \
   UINT32_C(0), UINT32_C(0)}

typedef struct {
  uint32_t size;
  uint32_t version;
  uint32_t profile_id;
  hap_camera_pixel_format_t pixel_format;
  hap_camera_byte_order_t byte_order;
  uint32_t width;
  uint32_t height;
  uint32_t maximum_fps;
  size_t maximum_payload_bytes;
  uint32_t compressed;
} hap_camera_profile_t;

#define HAP_CAMERA_PROFILE_INITIALIZER                                       \
  {(uint32_t)sizeof(hap_camera_profile_t), HAP_CAMERA_PROFILE_VERSION,       \
   UINT32_C(0), UINT32_C(0), UINT32_C(0), UINT32_C(0), UINT32_C(0),         \
   UINT32_C(0), (size_t)0, UINT32_C(0)}

typedef struct {
  uint32_t size;
  uint32_t version;
  uint32_t profile_id;
} hap_camera_capture_config_t;

#define HAP_CAMERA_CAPTURE_CONFIG_INITIALIZER(profile_id_)                   \
  {(uint32_t)sizeof(hap_camera_capture_config_t),                            \
   HAP_CAMERA_CAPTURE_CONFIG_VERSION, (profile_id_)}

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_camera_pixel_format_t pixel_format;
  hap_camera_byte_order_t byte_order;
  uint32_t width;
  uint32_t height;
  uint32_t stride_bytes;
  const uint8_t *data;
  size_t data_size_bytes;
  uint64_t captured_at_us;
  uint64_t sequence;
  hap_camera_frame_flags_t flags;
} hap_camera_frame_view_t;

#define HAP_CAMERA_FRAME_VIEW_INITIALIZER                                    \
  {(uint32_t)sizeof(hap_camera_frame_view_t), HAP_CAMERA_FRAME_VIEW_VERSION, \
   UINT32_C(0), UINT32_C(0), UINT32_C(0), UINT32_C(0), UINT32_C(0), NULL,   \
   (size_t)0, HAP_CAMERA_TIMESTAMP_UNKNOWN_US, UINT64_C(0), UINT32_C(0)}

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_camera_lifecycle_state_t lifecycle_state;
  hap_camera_capture_state_t capture_state;
  uint32_t active_profile_id;
  uint64_t capture_generation;
  uint32_t outstanding_frames;
  uint64_t acquired_frames;
  uint64_t released_frames;
  uint64_t acquire_timeouts;
  uint64_t provider_drops;
  uint64_t late_frames;
  uint64_t latest_sequence;
  uint64_t latest_captured_at_us;
  hap_status_t last_error;
} hap_camera_status_t;

#define HAP_CAMERA_STATUS_INITIALIZER                                        \
  {(uint32_t)sizeof(hap_camera_status_t), HAP_CAMERA_STATUS_VERSION,         \
   UINT32_C(0), UINT32_C(0), UINT32_C(0), UINT64_C(0), UINT32_C(0),         \
   UINT64_C(0), UINT64_C(0), UINT64_C(0), UINT64_C(0), UINT64_C(0),         \
   UINT64_C(0), HAP_CAMERA_TIMESTAMP_UNKNOWN_US, HAP_OK}

/* 能力和 Profile 是 create 时取得的不可变快照，查询不会访问硬件。 */
hap_status_t hap_camera_get_capabilities(
    const hap_camera_t *camera,
    hap_camera_capabilities_t *out_capabilities);
hap_status_t hap_camera_get_profile(
    const hap_camera_t *camera, uint32_t profile_index,
    hap_camera_profile_t *out_profile);

/* Capture 控制由 Owner 串行调用；timeout_ms 必须为有限非零值。
 * 每次调用的预算由产品选择，不是整次拍照的总预算；Framework 不自动重拍。
 * acquire 失败时 out_frame 为 NULL；仍需停止 Capture 完成 Provider 清理。
 * stop_capture 进入停止流程后若清理失败，会保留资源和停止状态，可重试；
 * 成功后才允许 start_capture。不得用 destroy 绕过尚未完成的清理。
 */
hap_status_t hap_camera_start_capture(
    hap_camera_t *camera, const hap_camera_capture_config_t *config,
    uint32_t timeout_ms);
hap_status_t hap_camera_acquire_frame(
    hap_camera_t *camera, hap_camera_frame_t **out_frame,
    uint32_t timeout_ms);
hap_status_t hap_camera_stop_capture(
    hap_camera_t *camera, uint32_t timeout_ms);

/* View 只在对应 Lease 未释放期间有效。每个 Frame 必须且只能成功释放一次。
 * release 失败时调用方仍持有 Frame，必须保留并重试，不得丢弃句柄。
 */
hap_status_t hap_camera_frame_get_view(
    const hap_camera_frame_t *frame, hap_camera_frame_view_t *out_view);
hap_status_t hap_camera_frame_release(hap_camera_frame_t *frame);

hap_status_t hap_camera_get_status(
    const hap_camera_t *camera, hap_camera_status_t *out_status);

#ifdef __cplusplus
}
#endif

#endif
