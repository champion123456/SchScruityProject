/*
 * ESP32 ESP-LCD Device Provider -- platform Bootstrap adapter.
 *
 * The implementation is delivered by the HAP binary SDK. Product Composition
 * selects either a Framework Board preset or custom Board wiring plus a
 * factory that calls the selected controller component's
 * esp_lcd_new_panel_xxx().
 */
#ifndef HAP_ESP32_BOOTSTRAP_OUTPUT_DISPLAY_ESP_LCD_H
#define HAP_ESP32_BOOTSTRAP_OUTPUT_DISPLAY_ESP_LCD_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include <driver/spi_master.h>
#include <esp_err.h>
#include <esp_lcd_panel_io.h>
#include <esp_lcd_panel_ops.h>

#include <hap/error.h>
#include <hap_extension/output/display/display_device_provider.h>
#include <hap_extension/output/display/display_device_control.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_ESP32_ESP_LCD_DEVICE_CONFIG_VERSION UINT32_C(3)

/*
 * Creates a controller panel on the already-created ESP-LCD Panel IO.
 * Composition implements this callback by calling the selected package's
 * esp_lcd_new_panel_xxx(). factory_context is borrowed until Provider destroy.
 */
typedef esp_err_t (*hap_esp32_esp_lcd_panel_factory_fn)(
    esp_lcd_panel_io_handle_t panel_io, const void *factory_context,
    esp_lcd_panel_handle_t *out_panel);

/*
 * Optional Board hooks. prepare/unprepare own Board resources that are not
 * owned by ESP-LCD (for example a backlight GPIO or an IO expander). set_power
 * runs in addition to esp_lcd_panel_disp_on_off() and may apply brightness or
 * Board power. prepare and unprepare must either both be provided or both be
 * NULL. hook_context is borrowed until Provider destroy. All hooks must support
 * a later stop -> start cycle.
 */
typedef esp_err_t (*hap_esp32_esp_lcd_prepare_fn)(void *hook_context);
typedef esp_err_t (*hap_esp32_esp_lcd_set_power_fn)(
    esp_lcd_panel_handle_t panel, bool enabled, void *hook_context);
typedef esp_err_t (*hap_esp32_esp_lcd_unprepare_fn)(void *hook_context);

typedef struct {
  uint32_t size;
  uint32_t version;
  /* 非空稳定 ID；同一固件中每个物理 Display Provider 必须唯一。 */
  const char *provider_id;
  /* 物理 RGB565 Panel 尺寸，不是素材或逻辑页面尺寸。 */
  uint32_t width;
  uint32_t height;
  /* 1 表示 Renderer 在提交前交换每个 RGB565 像素的两个字节；只能为 0/1。 */
  uint32_t swap_color_bytes;
  /*
   * Provider 独占的 SPI/QSPI Bus 和 ESP-LCD Panel IO 配置。GPIO、SPI Host、
   * cmd/param bit 宽、QSPI flags、PCLK、queue_depth 和 max_transfer_sz 必须来自
   * 同一块板的原理图/BSP/已验证基线，不能只按控制器型号猜测。
   */
  spi_host_device_t spi_host;
  spi_bus_config_t bus_config;
  spi_dma_chan_t dma_channel;
  /* flags.psram_dma_direct also selects PSRAM for Provider transfer buffers;
   * otherwise they use internal RAM. Allocation uses the native SPI bus DMA
   * alignment. PSRAM direct mode requires native target/config support. */
  esp_lcd_panel_io_spi_config_t panel_io_config;
  /*
   * Board Preset 或 Product 选择的控制器工厂。必填；Provider start 时在已经创建
   * 的 Panel IO 上调用一次，通常桥接 esp_lcd_new_panel_ili9341/co5300 等官方 API。
   */
  hap_esp32_esp_lcd_panel_factory_fn panel_factory;
  /* 工厂只借用该上下文，生命周期必须覆盖 Provider destroy。 */
  const void *factory_context;
  /* Panel init 后显式应用；只能为 0/1，1=启用变换，0=关闭变换。
   * 即使为 0 也调用 Panel 的 swap_xy/mirror，不保留驱动初始化的变换。 */
  uint32_t mirror_x;
  uint32_t mirror_y;
  uint32_t swap_xy;
  /*
   * 可选 Board 生命周期 Hook，用于背光、IO Expander、LCD 电源或控制器亮度。
   * prepare/unprepare 必须同时提供或同时为 NULL；set_power 可独立省略。
   */
  hap_esp32_esp_lcd_prepare_fn prepare;
  hap_esp32_esp_lcd_set_power_fn set_power;
  hap_esp32_esp_lcd_unprepare_fn unprepare;
  /* Hook 只借用该上下文，生命周期必须覆盖 Provider destroy。 */
  void *hook_context;
  /* DARK_START requires a reset/init sequence that never enables output.
   * PRE_ACTIVATE_TRANSFER additionally guarantees GRAM writes while OFF.
   * The framework does not infer either guarantee from the controller name. */
  hap_display_device_guarantees_t lifecycle_guarantees;
  esp_err_t (*set_brightness)(esp_lcd_panel_handle_t panel, uint32_t percent, void *hook_context);
  uint32_t initial_brightness_percent;
  /* Region granularity in logical panel coordinates after mirror/swap.
   * 0 or 1 means unrestricted; otherwise dimensions and submitted regions must
   * obey the corresponding Device Info alignment. Set from controller limits. */
  uint32_t region_alignment_x;
  uint32_t region_alignment_y;
} hap_esp32_esp_lcd_device_config_t;

#define HAP_ESP32_ESP_LCD_DEVICE_CONFIG_INITIALIZER(                           \
    provider_id_, width_, height_, spi_host_, bus_config_, io_config_,         \
    panel_factory_, factory_context_)                                          \
  {(uint32_t)sizeof(hap_esp32_esp_lcd_device_config_t),                        \
   HAP_ESP32_ESP_LCD_DEVICE_CONFIG_VERSION,                                    \
   (provider_id_),                                                             \
   (width_),                                                                   \
   (height_),                                                                  \
   UINT32_C(0),                                                                \
   (spi_host_),                                                                \
   (bus_config_),                                                              \
   SPI_DMA_CH_AUTO,                                                            \
   (io_config_),                                                               \
   (panel_factory_),                                                           \
   (factory_context_),                                                         \
   UINT32_C(0),                                                                \
   UINT32_C(0),                                                                \
   UINT32_C(0),                                                                \
   NULL,                                                                       \
   NULL,                                                                       \
   NULL,                                                                       \
   NULL, 0, NULL, 100, 1, 1}

/*
 * 创建 RGB565 SPI/QSPI Display Device Provider。
 *
 * 配置由 Product 的板级模块持有，包含接线、初始化表、字节序和 panel_factory。
 * 板级模块可以随产品编译，并在自己的 idf_component.yml 声明实际使用的官方
 * Controller Component；未选择的控制器包不会由 SDK 强制安装。
 *
 * 配置可使用 HAP_ESP32_ESP_LCD_DEVICE_CONFIG_INITIALIZER 初始化，必须完整满足
 * 本 Header 的资源所有权和 ESP-LCD 回调要求；不要求内置 Board Catalog。
 *
 * Provider started 期间独占配置的 SPI Host、Panel IO、Panel 和 Board Hook 资源。
 * Product/BSP 不得再次初始化、写入或释放相同资源。Renderer 创建成功后通常接管
 * Provider；Provider 最终由 Renderer/Display 生命周期销毁。
 * panel_io_config.on_color_trans_done 与 user_ctx 由本 Adapter 保留，调用方必须均
 * 设为 NULL。
 *
 * 支持的控制器 Component 必须实现标准 ESP-LCD panel reset/init/draw_bitmap 合同，
 * 并产生 color-transfer completion 回调。RGB/DPI/MIPI framebuffer、单色屏和
 * 电子纸 refresh/BUSY 语义不满足该合同，需要其他 Device Provider。
 *
 * create 只复制配置和分配 Provider 对象，不访问 GPIO 或创建 Bus；真实硬件资源
 * 在 Provider start 时获取。out_provider 在失败时为 NULL。版本/结构不匹配、保留
 * 回调被占用、尺寸或 Bus 配置非法会返回参数/不支持错误；创建成功后可进入统一的
 * start -> activate -> quiesce -> stop -> destroy 生命周期。
 */
hap_status_t hap_esp32_bootstrap_esp_lcd_device_provider_create(
    const hap_esp32_esp_lcd_device_config_t *config,
    hap_display_device_provider_t **out_provider);

#ifdef __cplusplus
}
#endif

#endif
