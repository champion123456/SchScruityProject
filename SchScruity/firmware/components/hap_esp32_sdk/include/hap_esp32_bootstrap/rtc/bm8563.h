/* BM8563 RTC —— ESP32 Bootstrap 层：借用共享 I2C 的日历时间源。 */
#ifndef HAP_ESP32_BOOTSTRAP_RTC_BM8563_H
#define HAP_ESP32_BOOTSTRAP_RTC_BM8563_H

#include <hap/rtc.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_ESP32_BM8563_CONFIG_VERSION UINT32_C(1)
#define HAP_ESP32_BM8563_I2C_ADDRESS UINT32_C(0x51)

typedef struct {
  uint32_t size;
  uint32_t version;
  /* 点分段 Provider ID；格式和长度遵循 RTC Provider SPI，创建时深拷贝。 */
  const char *provider_id;
  /*
   * 借用已初始化的 ESP-IDF i2c_master_bus_handle_t。Composition 保持唯一
   * 总线 Owner，并保证其存活到 RTC destroy 成功；本 Provider 只管理自己
   * 添加的 0x51 设备节点，同一芯片不得再由其他驱动或对象并发读写。
   */
  void *borrowed_i2c_bus_handle;
  /* 设备节点时钟：1..400000 Hz；实际速率需符合供电电压及总线条件。 */
  uint32_t i2c_clock_hz;
  /*
   * 单次寄存器事务的有限 I/O 等待上限：1..UINT32_MAX-1 ms；大于
   * INT32_MAX 时由 ESP-IDF HAL 截为 INT32_MAX。不是整个 API 的总时限，
   * 不包含 Framework/HAL mutex 排队时间；一次调用包含多个事务。
   */
  uint32_t operation_timeout_ms;
} hap_esp32_bm8563_config_t;

#define HAP_ESP32_BM8563_CONFIG_INITIALIZER(provider_id_, borrowed_bus_)   \
  {(uint32_t)sizeof(hap_esp32_bm8563_config_t),                           \
   HAP_ESP32_BM8563_CONFIG_VERSION, (provider_id_), (borrowed_bus_),       \
   UINT32_C(100000), UINT32_C(200)}

/*
 * 支持 BM8563，不适用于同地址的 PCF85063A。芯片没有可用于
 * 可靠识别型号的 ID，Composition 必须确认实际器件；此工厂不依赖 Board。
 * create 仅分配软件对象，start 才包装借用总线并访问芯片。start 失败后可
 * 重试 start 或 destroy；stop 删除设备节点和软件包装，不设置硬件 STOP，
 * 不停止物理 RTC 走时，也不删除借用总线。失败释放保留对象供生命周期重试。
 *
 * 芯片始终按 UTC 存储，年份映射为 2000..2099；超出范围的 set 返回
 * INVALID_ARGUMENT，世纪位 C=1 的 19xx 时间返回 INVALID_STATE。原有本地时间必须先用 set_time_utc 显式校准，不能仅凭
 * VL=0 判断存储时区。VL/STOP/TESTC=1、测试模式或非法 BCD/日期使 read 返回
 * INVALID_STATE；start 允许尚未校准的芯片，测试模式则拒绝 start/set。
 * 写入冻结计时，整组写日期并清 VL/TESTC，再恢复运行和核验。任何写阶段失败后，
 * 当前对象的 read 持续返回 INVALID_STATE（跨 stop/start 保留），直到完整
 * set 成功；失败可能保留硬件 STOP，须重试校准，不隐式复位或伪造有效时间。
 *
 * 使用 BM8563 固定 24 小时制；不配置时钟输出、闹钟和备用电源；Board 负责供电与
 * 晶振条件。destroy 不擦除时间；掉电保持能力和走时精度需实际硬件验证。
 * config 支持更大的 size，未知 version 返回 UNSUPPORTED；任意失败均将
 * 有效 out_rtc 清为 NULL。成功后通过 RTC Bootstrap 管理生命周期。
 */
hap_status_t hap_esp32_bootstrap_bm8563_create(
    const hap_esp32_bm8563_config_t *config, hap_rtc_t **out_rtc);

#ifdef __cplusplus
}
#endif
#endif
