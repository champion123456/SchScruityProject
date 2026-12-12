/* Camera Provider SPI —— Extension 层：可替换图像采集后端。 */
#ifndef HAP_EXTENSION_MEDIA_CAMERA_PROVIDER_H
#define HAP_EXTENSION_MEDIA_CAMERA_PROVIDER_H

#include <stddef.h>
#include <stdint.h>

#include <hap/error.h>
#include <hap/media/camera.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_CAMERA_PROVIDER_OPS_VERSION UINT32_C(1)
#define HAP_CAMERA_PROVIDER_CONFIG_VERSION UINT32_C(1)
#define HAP_CAMERA_PROVIDER_FRAME_VERSION UINT32_C(1)
#define HAP_CAMERA_PROVIDER_STATUS_VERSION UINT32_C(1)
#define HAP_CAMERA_PROVIDER_ID_MAX_BYTES UINT32_C(95)

typedef struct {
  uint32_t size;
  uint32_t version;
  uint64_t dropped_frames;
  uint64_t late_frames;
} hap_camera_provider_status_t;

#define HAP_CAMERA_PROVIDER_STATUS_INITIALIZER                               \
  {(uint32_t)sizeof(hap_camera_provider_status_t),                           \
   HAP_CAMERA_PROVIDER_STATUS_VERSION, UINT64_C(0), UINT64_C(0)}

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
  hap_camera_frame_flags_t flags;
  void *provider_frame_handle;
} hap_camera_provider_frame_t;

#define HAP_CAMERA_PROVIDER_FRAME_INITIALIZER                                \
  {(uint32_t)sizeof(hap_camera_provider_frame_t),                            \
   HAP_CAMERA_PROVIDER_FRAME_VERSION, UINT32_C(0), UINT32_C(0),             \
   UINT32_C(0), UINT32_C(0), UINT32_C(0), NULL, (size_t)0,                  \
   HAP_CAMERA_TIMESTAMP_UNKNOWN_US, UINT32_C(0), NULL}

/*
 * get_capabilities/get_profile 只返回静态能力，不访问硬件。Framework 在 create
 * 时复制快照。acquire_frame 成功后 provider_frame_handle 的唯一归还入口是
 * release_frame。release_frame 失败时句柄必须保持有效，允许调用方重试；成功后
 * 才转移所有权。acquire_frame 失败但返回非空句柄时，Framework 也负责归还；
 * 若归还失败，Framework 保留句柄并在 stop_capture/quiesce 时重试。未返回句柄
 * 的内部帧由 Provider 自己清理，end_capture 成功必须保证这些资源已释放。
 * cancel_acquire 取消调用方等待；Provider 必须隔离并归还迟到帧。
 * begin_capture/acquire_frame/end_capture/quiesce 必须遵守调用方的有限等待
 * 预算。Framework 不会强制终止 Provider 或在其仍访问帧时销毁资源。
 */
typedef struct {
  uint32_t size;
  uint32_t version;
  hap_status_t (*get_capabilities)(
      void *provider_context,
      hap_camera_capabilities_t *out_capabilities);
  hap_status_t (*get_profile)(
      void *provider_context, uint32_t profile_index,
      hap_camera_profile_t *out_profile);
  hap_status_t (*get_status)(
      void *provider_context, hap_camera_provider_status_t *out_status);
  hap_status_t (*start)(void *provider_context);
  hap_status_t (*activate)(void *provider_context);
  hap_status_t (*begin_capture)(
      void *provider_context, const hap_camera_capture_config_t *config,
      uint32_t timeout_ms);
  hap_status_t (*acquire_frame)(
      void *provider_context, hap_camera_provider_frame_t *out_frame,
      uint32_t timeout_ms);
  hap_status_t (*release_frame)(
      void *provider_context, void *provider_frame_handle);
  hap_status_t (*cancel_acquire)(void *provider_context);
  hap_status_t (*end_capture)(void *provider_context, uint32_t timeout_ms);
  hap_status_t (*quiesce)(void *provider_context, uint32_t timeout_ms);
  hap_status_t (*stop)(void *provider_context);
  hap_status_t (*destroy)(void *provider_context);
} hap_camera_provider_ops_t;

#define HAP_CAMERA_PROVIDER_OPS_INITIALIZER(                                  \
    capabilities_, profile_, status_, start_, activate_, begin_, acquire_,   \
    release_, cancel_, end_, quiesce_, stop_, destroy_)                       \
  {(uint32_t)sizeof(hap_camera_provider_ops_t),                              \
   HAP_CAMERA_PROVIDER_OPS_VERSION, (capabilities_), (profile_), (status_),  \
   (start_), (activate_), (begin_), (acquire_), (release_), (cancel_),       \
   (end_), (quiesce_), (stop_), (destroy_)}

typedef struct {
  uint32_t size;
  uint32_t version;
  const char *provider_id;
  hap_camera_provider_ops_t ops;
  void *provider_context;
} hap_camera_provider_config_t;

#define HAP_CAMERA_PROVIDER_CONFIG_INITIALIZER(provider_id_, ops_, context_) \
  {(uint32_t)sizeof(hap_camera_provider_config_t),                           \
   HAP_CAMERA_PROVIDER_CONFIG_VERSION, (provider_id_), (ops_), (context_)}

/* 成功后 Framework 接管 provider_context；失败时所有权仍归调用方。 */
hap_status_t hap_camera_provider_create(
    const hap_camera_provider_config_t *config, hap_camera_t **out_camera);

#ifdef __cplusplus
}
#endif

#endif
