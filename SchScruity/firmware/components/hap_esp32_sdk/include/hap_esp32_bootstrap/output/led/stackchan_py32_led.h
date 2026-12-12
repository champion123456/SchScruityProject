/*
 * StackChan PY32 LED —— ESP32 平台 Bootstrap 层的左右机身灯带适配器。
 * 面向 Composition，同时创建共享同一 PY32 控制器的两个通用 LED 实例。
 */
#ifndef HAP_ESP32_BOOTSTRAP_OUTPUT_STACKCHAN_PY32_LED_H
#define HAP_ESP32_BOOTSTRAP_OUTPUT_STACKCHAN_PY32_LED_H

#include <stdint.h>

#include <hap/error.h>
#include <hap/output/led/led.h>
#include <hap_bootstrap/output/led/led_runtime.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_ESP32_STACKCHAN_PY32_LED_CONFIG_VERSION UINT32_C(1)
#define HAP_ESP32_STACKCHAN_PY32_LED_DEFAULT_ADDRESS UINT32_C(0x6F)
#define HAP_ESP32_STACKCHAN_PY32_LED_ALTERNATE_ADDRESS UINT32_C(0x71)
#define HAP_ESP32_STACKCHAN_PY32_LED_DEFAULT_I2C_CLOCK_HZ UINT32_C(100000)
#define HAP_ESP32_STACKCHAN_PY32_LED_DEFAULT_STARTUP_TIMEOUT_MS UINT32_C(1000)

typedef struct {
  uint32_t size;
  uint32_t version;
  /* 两个 Provider ID 必须不同；成功创建后由各自的 LED Runtime 成员深拷贝。 */
  const char *left_provider_id;
  const char *right_provider_id;
  /* 借用已初始化的 ESP-IDF I2C 总线，且总线必须存活到两个 LED 全部销毁。 */
  void *borrowed_i2c_bus_handle;
  /* StackChan PY32 只允许默认 0x6F 或 ADD_SEL 选定的备用地址 0x71。 */
  uint32_t i2c_address;
  /* PY32 I2C 设备节点的 SCL 时钟频率，必须非零；默认 100 kHz。 */
  uint32_t i2c_clock_hz;
  /* 首次 start 的硬件初始化超时；必须是 1～UINT32_MAX-1。 */
  uint32_t startup_timeout_ms;
} hap_esp32_stackchan_py32_led_config_t;

#define HAP_ESP32_STACKCHAN_PY32_LED_CONFIG_INITIALIZER(                     \
    left_provider_id_, right_provider_id_, borrowed_i2c_bus_handle_)         \
  {(uint32_t)sizeof(hap_esp32_stackchan_py32_led_config_t),                   \
   HAP_ESP32_STACKCHAN_PY32_LED_CONFIG_VERSION, (left_provider_id_),         \
   (right_provider_id_), (borrowed_i2c_bus_handle_),                         \
   HAP_ESP32_STACKCHAN_PY32_LED_DEFAULT_ADDRESS,                              \
   HAP_ESP32_STACKCHAN_PY32_LED_DEFAULT_I2C_CLOCK_HZ,                        \
   HAP_ESP32_STACKCHAN_PY32_LED_DEFAULT_STARTUP_TIMEOUT_MS}

/*
 * 被动创建左右两个 hap_led_t：左侧对应像素 0～5，右侧对应像素 6～11。
 * 两个实例共享 LED Runtime、唯一 PY32 后端和 12 像素影子帧；它们分别使用
 * hap_bootstrap_led_* 生命周期，但 PY32 只在首次 start 初始化、最后 stop 停用。
 * Adapter 仅释放自己创建的 I2C 设备节点，从不创建或销毁借用总线，也不触碰
 * PY32 IO1/VM_EN 舵机供电控制。Product 继续使用现有 hap/output/led/led.h。
 * 两个输出参数必须非空且不同；任一创建失败时，两个输出保持为空且资源全部回滚。
 */
hap_status_t hap_esp32_bootstrap_stackchan_py32_led_create(
    hap_led_runtime_t *runtime,
    const hap_esp32_stackchan_py32_led_config_t *config,
    hap_led_t **out_left_led, hap_led_t **out_right_led);

#ifdef __cplusplus
}
#endif

#endif
