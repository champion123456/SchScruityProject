/* ESP32 INA226 —— Composition 层：借用系统总线的电池电压观测。 */
#ifndef HAP_ESP32_BOOTSTRAP_SENSING_INA226_H
#define HAP_ESP32_BOOTSTRAP_SENSING_INA226_H

#include <stdint.h>

#include <hap/sensing/battery.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_ESP32_INA226_BATTERY_CONFIG_VERSION UINT32_C(1)

typedef struct {
  uint32_t size;
  uint32_t version;
  /* 遵循 Battery Provider SPI 的点分段标识规则。 */
  const char *provider_id;
  /* 借用已初始化的 IDF i2c_master_bus_handle_t；必须存活至 Facade destroy。 */
  void *borrowed_i2c_bus_handle;
  /* 7 位地址 0x40～0x4f，时钟 1～400000 Hz。 */
  uint32_t i2c_address;
  uint32_t i2c_clock_hz;
} hap_esp32_ina226_battery_config_t;

/* 初始化默认地址为 0x41、时钟为 400 kHz，并非板型限制。
 * Composition 必须按实际接线覆盖地址/时钟并提供已初始化的总线；不选择 GPIO。 */
#define HAP_ESP32_INA226_BATTERY_CONFIG_INITIALIZER(provider_id_, bus_)       \
  {(uint32_t)sizeof(hap_esp32_ina226_battery_config_t),                         \
   HAP_ESP32_INA226_BATTERY_CONFIG_VERSION, (provider_id_), (bus_),           \
   UINT32_C(0x41), UINT32_C(400000)}

/*
 * passive create；随后用 Battery Bootstrap 生命周期管理。start 验证 INA226 ID，
 * 每笔启动 I/O 上限 100 ms。只拥有自己的 I2C device node，不初始化/删除借用总线，
 * 不写配置、校准、告警或电源寄存器。电源 Owner 须保持 INA226 连续总线电压转换
 * (mode 6/7，芯片上电默认 mode 7)；其他模式 read 返回 INVALID_STATE。
 * read 的全部寄存器事务共用有限 deadline。只输出电压，零值视为未知；不据电压
 * 判断电池存在、充电或百分比。合并 AXP2101 状态前须验证具体板型的电池连接
 * 与状态语义；本 Adapter 不访问 AXP2101。
 * 不得与另一个 INA226 Driver 并用；如由官方 BSP 持有 INA226，应改用其读取入口
 * 经 Battery Provider SPI 接入。原有板级电源 Owner 保持不变。
 * 创建成功后由 Facade 持有 Adapter；destroy 失败保留所有权，可重试。
 */
hap_status_t hap_esp32_bootstrap_ina226_battery_create(
    const hap_esp32_ina226_battery_config_t *config,
    hap_battery_t **out_battery);

#ifdef __cplusplus
}
#endif

#endif
