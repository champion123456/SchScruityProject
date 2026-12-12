/* ESP32 Camera Bootstrap —— esp32-camera 到 HAP Camera 的平台 Adapter。 */
#ifndef HAP_ESP32_BOOTSTRAP_MEDIA_ESP_CAMERA_H
#define HAP_ESP32_BOOTSTRAP_MEDIA_ESP_CAMERA_H

#include <stddef.h>
#include <stdint.h>

#include <driver/gpio.h>
#include <driver/i2c_types.h>
#include <driver/ledc.h>
#include <esp_camera.h>

#include <hap/error.h>
#include <hap/media/camera.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_ESP32_CAMERA_PROFILE_CONFIG_VERSION UINT32_C(1)
#define HAP_ESP32_CAMERA_CONFIG_VERSION UINT32_C(1)

typedef hap_status_t (*hap_esp32_camera_privacy_indicator_fn)(
    void *context, uint32_t enabled);

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_camera_profile_t profile;
  pixformat_t esp32_pixel_format;
  framesize_t esp32_frame_size;
} hap_esp32_camera_profile_config_t;

#define HAP_ESP32_CAMERA_PROFILE_CONFIG_INITIALIZER(profile_, pixel_, frame_) \
  {(uint32_t)sizeof(hap_esp32_camera_profile_config_t),                      \
   HAP_ESP32_CAMERA_PROFILE_CONFIG_VERSION, (profile_), (pixel_), (frame_)}

typedef struct {
  uint32_t size;
  uint32_t version;
  const char *provider_id;
  const hap_esp32_camera_profile_config_t *profiles;
  uint32_t profile_count;
  uint32_t default_profile_id;

  gpio_num_t pin_pwdn;
  gpio_num_t pin_reset;
  /* GPIO_NUM_NC selects an externally supplied sensor clock. The Board owns
   * that clock; xclk_frequency_hz still specifies its actual frequency. */
  gpio_num_t pin_xclk;
  gpio_num_t pin_d0;
  gpio_num_t pin_d1;
  gpio_num_t pin_d2;
  gpio_num_t pin_d3;
  gpio_num_t pin_d4;
  gpio_num_t pin_d5;
  gpio_num_t pin_d6;
  gpio_num_t pin_d7;
  gpio_num_t pin_vsync;
  gpio_num_t pin_href;
  gpio_num_t pin_pclk;
  gpio_num_t pin_sccb_sda;
  gpio_num_t pin_sccb_scl;
  i2c_port_num_t sccb_i2c_port;
  uint32_t xclk_frequency_hz;
  ledc_timer_t ledc_timer;
  ledc_channel_t ledc_channel;
  uint32_t jpeg_quality;
  uint32_t frame_buffer_count;
  camera_fb_location_t frame_buffer_location;
  camera_grab_mode_t grab_mode;

  uint32_t worker_stack_size_bytes;
  uint32_t worker_stop_timeout_ms;
  uint32_t privacy_indicator_required;
  hap_esp32_camera_privacy_indicator_fn set_privacy_indicator;
  void *privacy_indicator_context;
} hap_esp32_camera_config_t;

/*
 * create 只复制配置并创建 HAP Facade，不访问 Camera 硬件。成功后 Camera 接管
 * Adapter Context。SCCB 可通过 sccb_i2c_port 借用 Board 已初始化的 I2C Bus；
 * 此时 pin_sccb_sda/pin_sccb_scl 使用 GPIO_NUM_NC。
 * 采集超时仅结束调用者等待；底层取帧退出后才可完成 stop_capture 的清理。
 * stop_capture 超时后须保留对象并重试，成功后才可开始新拍摄或继续销毁。
 * 不并发 deinit 或强制删除正在取帧的任务。若底层驱动始终不返回，Adapter
 * 无法保证进程内恢复；由设备 Owner 决定系统级恢复，不允许提前释放资源。
 */
hap_status_t hap_esp32_bootstrap_camera_create(
    const hap_esp32_camera_config_t *config, hap_camera_t **out_camera);

#ifdef __cplusplus
}
#endif

#endif
