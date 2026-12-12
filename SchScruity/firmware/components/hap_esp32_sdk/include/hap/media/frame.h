/* Media Frame -- shared immutable pixel-buffer lease. */
#ifndef HAP_MEDIA_FRAME_H
#define HAP_MEDIA_FRAME_H

#include <stddef.h>
#include <stdint.h>

#include <hap/error.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_MEDIA_FRAME_CONFIG_VERSION UINT32_C(1)
#define HAP_MEDIA_FRAME_VIEW_VERSION UINT32_C(1)
#define HAP_MEDIA_TIMESTAMP_UNKNOWN_US UINT64_MAX

typedef struct hap_media_frame hap_media_frame_t;
typedef uint32_t hap_media_pixel_format_t;
typedef uint32_t hap_media_byte_order_t;

#define HAP_MEDIA_PIXEL_FORMAT_RGB565 UINT32_C(1)
#define HAP_MEDIA_PIXEL_FORMAT_JPEG UINT32_C(2)

#define HAP_MEDIA_BYTE_ORDER_NOT_APPLICABLE UINT32_C(0)
#define HAP_MEDIA_BYTE_ORDER_LITTLE_ENDIAN UINT32_C(1)
#define HAP_MEDIA_BYTE_ORDER_BIG_ENDIAN UINT32_C(2)

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_media_pixel_format_t pixel_format;
  hap_media_byte_order_t byte_order;
  uint32_t width;
  uint32_t height;
  uint32_t stride_bytes;
  const uint8_t *data;
  size_t data_size_bytes;
  uint64_t captured_at_us;
  uint64_t sequence;
} hap_media_frame_view_t;

#define HAP_MEDIA_FRAME_VIEW_INITIALIZER                                     \
  {(uint32_t)sizeof(hap_media_frame_view_t), HAP_MEDIA_FRAME_VIEW_VERSION,   \
   UINT32_C(0), UINT32_C(0), UINT32_C(0), UINT32_C(0), UINT32_C(0), NULL,   \
   (size_t)0, HAP_MEDIA_TIMESTAMP_UNKNOWN_US, UINT64_C(0)}

/* Called exactly once when the final Frame reference is released. */
typedef void (*hap_media_frame_release_fn)(void *release_context);

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_media_frame_view_t view;
  hap_media_frame_release_fn release;
  void *release_context;
} hap_media_frame_config_t;

#define HAP_MEDIA_FRAME_CONFIG_INITIALIZER                                   \
  {(uint32_t)sizeof(hap_media_frame_config_t),                               \
   HAP_MEDIA_FRAME_CONFIG_VERSION, HAP_MEDIA_FRAME_VIEW_INITIALIZER, NULL,  \
   NULL}

/*
 * Creates one immutable Frame with an initial reference owned by the caller.
 * Pixel bytes are borrowed; release_context must keep them valid until the
 * final hap_media_frame_release(). The release callback may be NULL only for
 * storage whose lifetime is guaranteed to outlive every Frame reference.
 */
hap_status_t hap_media_frame_create(const hap_media_frame_config_t *config,
                                    hap_media_frame_t **out_frame);
hap_status_t hap_media_frame_retain(hap_media_frame_t *frame);
void hap_media_frame_release(hap_media_frame_t *frame);
hap_status_t hap_media_frame_get_view(const hap_media_frame_t *frame,
                                      hap_media_frame_view_t *out_view);

#ifdef __cplusplus
}
#endif

#endif
