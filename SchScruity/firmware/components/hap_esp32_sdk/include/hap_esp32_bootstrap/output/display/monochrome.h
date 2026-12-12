/*
 * ESP32 Monochrome Display Device Provider -- RGB565-input adapter.
 *
 * The implementation is delivered by the HAP binary SDK. It keeps the
 * Framework Display Device Provider SPI V1 unchanged: Renderers still submit
 * RGB565 regions, while this adapter converts them to a stable row-major
 * MONO1 shadow frame and delegates physical I/O to a frame sink.
 */
#ifndef HAP_ESP32_BOOTSTRAP_OUTPUT_DISPLAY_MONOCHROME_H
#define HAP_ESP32_BOOTSTRAP_OUTPUT_DISPLAY_MONOCHROME_H

#include <stddef.h>
#include <stdint.h>

#include <hap/error.h>
#include <hap_extension/output/display/display_device_provider.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_ESP32_MONOCHROME_FRAME_SINK_OPS_VERSION UINT32_C(1)
#define HAP_ESP32_MONOCHROME_FRAME_SINK_VERSION UINT32_C(1)
#define HAP_ESP32_MONOCHROME_DEVICE_CONFIG_VERSION UINT32_C(1)

/*
 * Physical frame-sink contract used below the RGB565-to-MONO1 adapter.
 *
 * write_frame receives one complete, row-major MONO1 frame. Each row begins
 * at row_stride_bytes, bit 7 is the leftmost pixel, and 1 means white. The
 * call is synchronous: when it returns, the source frame is no longer
 * borrowed. The sink may repack this canonical layout into a controller's
 * native RAM order before transferring it.
 *
 * The lifecycle is start -> write/set_power -> stop -> destroy. destroy is
 * called only for an instance that is not started. A failed start must leave
 * the instance safe to destroy. A successful stop must release every Board,
 * bus and controller resource so the same configuration can be started again.
 */
typedef struct {
  uint32_t size;
  uint32_t version;
  hap_status_t (*start)(void *sink_context);
  hap_status_t (*write_frame)(void *sink_context, const uint8_t *frame,
                              size_t frame_bytes,
                              uint32_t row_stride_bytes);
  hap_status_t (*set_power)(void *sink_context, uint32_t enabled);
  hap_status_t (*stop)(void *sink_context);
  hap_status_t (*destroy)(void *sink_context);
} hap_esp32_monochrome_frame_sink_ops_t;

#define HAP_ESP32_MONOCHROME_FRAME_SINK_OPS_INITIALIZER(                     \
    start_, write_frame_, set_power_, stop_, destroy_)                       \
  {(uint32_t)sizeof(hap_esp32_monochrome_frame_sink_ops_t),                  \
   HAP_ESP32_MONOCHROME_FRAME_SINK_OPS_VERSION, (start_), (write_frame_),    \
   (set_power_), (stop_), (destroy_)}

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_esp32_monochrome_frame_sink_ops_t ops;
  void *sink_context;
} hap_esp32_monochrome_frame_sink_t;

#define HAP_ESP32_MONOCHROME_FRAME_SINK_INITIALIZER(ops_, context_)          \
  {(uint32_t)sizeof(hap_esp32_monochrome_frame_sink_t),                      \
   HAP_ESP32_MONOCHROME_FRAME_SINK_VERSION, (ops_), (context_)}

/*
 * Creates an inert frame-sink instance. The factory may allocate memory but
 * must not acquire GPIO, SPI or panel resources; those belong to sink start.
 * factory_context is borrowed until the enclosing Device Provider is
 * destroyed. On failure, out_sink must remain an all-zero value.
 */
typedef hap_status_t (*hap_esp32_monochrome_frame_sink_factory_fn)(
    const void *factory_context,
    hap_esp32_monochrome_frame_sink_t *out_sink);

typedef struct {
  uint32_t size;
  uint32_t version;
  /* Stable, non-empty ID; one physical Display requires one unique ID. */
  const char *provider_id;
  /* Logical dimensions accepted from the Framework RGB565 Renderer. */
  uint32_t width;
  uint32_t height;
  /*
   * RGB565 byte-order contract advertised to the Renderer. When 0, the
   * adapter consumes native little-endian RGB565 bytes. When 1, it consumes
   * the two bytes of every RGB565 pixel swapped. Board Presets are the single
   * source of this value; Products must not override it independently.
   */
  uint32_t swap_color_bytes;
  /* Required physical sink factory and its borrowed Board/controller data. */
  hap_esp32_monochrome_frame_sink_factory_fn frame_sink_factory;
  const void *factory_context;
} hap_esp32_monochrome_device_config_t;

#define HAP_ESP32_MONOCHROME_DEVICE_CONFIG_INITIALIZER(                      \
    provider_id_, width_, height_, factory_, factory_context_)               \
  {(uint32_t)sizeof(hap_esp32_monochrome_device_config_t),                   \
   HAP_ESP32_MONOCHROME_DEVICE_CONFIG_VERSION, (provider_id_), (width_),     \
   (height_), UINT32_C(0), (factory_), (factory_context_)}

/*
 * Creates an RGB565-input Display Device Provider backed by a MONO1 panel.
 *
 * Product code normally passes a Framework Board Preset directly. The
 * adapter uses Rec.601 luma plus an 8x8 ordered Bayer matrix; the pattern is
 * anchored to absolute screen coordinates so unchanged pixels remain stable
 * across frames. It owns a complete MONO1 shadow frame. Every successful
 * submit_region updates that shadow and immediately asks the sink to transfer
 * the complete frame. This V1 policy favors deterministic incremental updates
 * over bus efficiency and does not require a new present/commit SPI.
 *
 * The Provider reports HAP_DISPLAY_PIXEL_FORMAT_RGB565 because that is the
 * accepted submit format, not the panel's native storage format. Product,
 * Renderer and assets remain RGB565-aware only; the sink and Board Preset own
 * controller packing, initialization, pins and physical transfer.
 *
 * create copies scalar configuration and allocates objects but does not touch
 * hardware. During start..stop the Provider exclusively owns resources
 * acquired by the sink. Renderer/Display lifecycle normally assumes ownership
 * of the returned Provider after successful composition.
 */
hap_status_t hap_esp32_bootstrap_monochrome_device_provider_create(
    const hap_esp32_monochrome_device_config_t *config,
    hap_display_device_provider_t **out_provider);

#ifdef __cplusplus
}
#endif

#endif
