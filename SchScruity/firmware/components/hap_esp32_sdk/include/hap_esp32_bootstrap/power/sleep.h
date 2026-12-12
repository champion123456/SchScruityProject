/* ESP32 Sleep —— Composition 使用的 MCU 休眠与唤醒配置。 */
#ifndef HAP_ESP32_BOOTSTRAP_POWER_SLEEP_H
#define HAP_ESP32_BOOTSTRAP_POWER_SLEEP_H

#include <stdint.h>
#include <hap/error.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_ESP32_SLEEP_CONFIG_VERSION UINT32_C(1)
typedef uint32_t hap_esp32_sleep_mode_t;
#define HAP_ESP32_SLEEP_LIGHT ((hap_esp32_sleep_mode_t)0)
#define HAP_ESP32_SLEEP_DEEP ((hap_esp32_sleep_mode_t)1)

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_esp32_sleep_mode_t mode;
  /* -1 禁用 GPIO 唤醒；否则须为目标支持 EXT1 的 RTC GPIO。
   * Board 负责外部偏置、负载、电平与启动绑带兼容性。进入前须已释放；
   * 本接口不增加内部上下拉，不保证任意 GPIO 都能用于深睡唤醒。 */
  int32_t wake_gpio;
  /* 仅允许 0/1；表示 GPIO 唤醒的有效电平。 */
  uint32_t wake_active_level;
  /* 0 禁用定时器，否则 >=100 ms。GPIO 与定时器不能同时禁用。 */
  uint32_t wake_after_ms;
} hap_esp32_sleep_config_t;

#define HAP_ESP32_SLEEP_CONFIG_INITIALIZER \
  {(uint32_t)sizeof(hap_esp32_sleep_config_t), \
   HAP_ESP32_SLEEP_CONFIG_VERSION, HAP_ESP32_SLEEP_LIGHT, -1, 0U, 0U}

/*
 * 普通任务同步调用，调用方先静默输入/排空回调、停外设、保存数据；不得在
 * ISR、输入或设备回调中调用。调用期间独占 MCU 全部唤醒配置，不能与原生
 * ESP-IDF wake/sleep 操作并用；本接口重入返回 INVALID_STATE。
 * 验参失败不改变硬件。配置前清除旧 wake sources 与 EXT1 IO，返回时尝试
 * 清理本次配置并恢复 GPIO 数字功能；失败也执行清理，不恢复旧 wake 配置。
 * GPIO 已在有效电平时返回 INVALID_STATE；硬件拒绝休眠返回 WOULD_BLOCK。
 * Light 成功返回 HAP_OK；Deep 成功不返回，唤醒重新启动固件。
 * 不关闭 PMU/供电轨、不停止任何 HAP 对象、不承诺整板功耗。底层配置、休眠、
 * 清理失败返回对应错误；若同时失败，优先返回最初错误。失败后由 Owner
 * 恢复已停止外设，或重试。共享 USB 通道可能在休眠期间断开。
 */
hap_status_t hap_esp32_bootstrap_sleep_enter(
    const hap_esp32_sleep_config_t *config);

/*
 * 启动时由 Board 对实际配置过的唤醒 RTC GPIO 调用，解除 hold 并恢复数字
 * 功能。Deep wake 后包括已配置但未触发的 GPIO；不要对未接管 GPIO 批量调用。
 * 必须在初始化该 GPIO 的 Button/其他 Driver 前调用。有效但非 RTC GPIO
 * 返回 UNSUPPORTED；与本 Adapter 的 sleep_enter 并发返回 INVALID_STATE。
 */
hap_status_t hap_esp32_bootstrap_sleep_release_gpio(int32_t gpio);

/*
 * 只读启动/浅睡唤醒诊断；两个输出可为 NULL。
 * causes 为 ESP-IDF ESP_SLEEP_WAKEUP_* 的 (1u << 原生枚举值) 位图，允许多个
 * 原因，冷启动保留 UNDEFINED 位。gpio_mask 只在 EXT1 原因存在时有效，否则0。
 * 此平台诊断不代表外部 RTC 闹钟或 PMU 上电原因，不改变唤醒配置。
 */
void hap_esp32_bootstrap_sleep_get_wakeup(uint32_t *causes,
                                         uint64_t *gpio_mask);

#ifdef __cplusplus
}
#endif
#endif
