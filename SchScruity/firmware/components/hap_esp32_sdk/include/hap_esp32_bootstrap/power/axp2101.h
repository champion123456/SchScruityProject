/* ESP32 AXP2101 —— Composition 使用的 PMU Owner 与 Battery Adapter。 */
#ifndef HAP_ESP32_BOOTSTRAP_POWER_AXP2101_H
#define HAP_ESP32_BOOTSTRAP_POWER_AXP2101_H

#include <stdbool.h>
#include <stdint.h>
#include <hap/error.h>
#include <hap/sensing/battery.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_ESP32_AXP2101_VERSION UINT32_C(1)
#define HAP_ESP32_AXP2101_I2C_ADDRESS UINT32_C(0x34)
typedef struct hap_esp32_axp2101 hap_esp32_axp2101_t;

typedef uint32_t hap_esp32_axp2101_event_t;
#define HAP_ESP32_AXP2101_EVENT_USB_INSERTED (UINT32_C(1) << 0)
#define HAP_ESP32_AXP2101_EVENT_USB_REMOVED (UINT32_C(1) << 1)
#define HAP_ESP32_AXP2101_EVENT_BATTERY_INSERTED (UINT32_C(1) << 2)
#define HAP_ESP32_AXP2101_EVENT_BATTERY_REMOVED (UINT32_C(1) << 3)
#define HAP_ESP32_AXP2101_EVENT_CHARGE_STARTED (UINT32_C(1) << 4)
#define HAP_ESP32_AXP2101_EVENT_CHARGE_DONE (UINT32_C(1) << 5)
#define HAP_ESP32_AXP2101_EVENT_BATTERY_LOW (UINT32_C(1) << 6)
#define HAP_ESP32_AXP2101_EVENT_BATTERY_CRITICAL (UINT32_C(1) << 7)
#define HAP_ESP32_AXP2101_EVENT_BATTERY_OVERVOLTAGE (UINT32_C(1) << 8)
#define HAP_ESP32_AXP2101_EVENT_CHARGE_TIMEOUT (UINT32_C(1) << 9)
#define HAP_ESP32_AXP2101_EVENT_CHIP_OVERHEAT (UINT32_C(1) << 10)
#define HAP_ESP32_AXP2101_EVENT_BATTERY_OVERCURRENT (UINT32_C(1) << 11)
#define HAP_ESP32_AXP2101_EVENT_LDO_OVERCURRENT (UINT32_C(1) << 12)
#define HAP_ESP32_AXP2101_EVENT_ALL UINT32_C(0x1fff)

typedef uint32_t hap_esp32_axp2101_ts_policy_t;
/* 保留已有热敏电阻配置。Adapter 不替产品选择电池温度曲线。 */
#define HAP_ESP32_AXP2101_TS_PRESERVE ((hap_esp32_axp2101_ts_policy_t)0)
/* 仅适用于集成方确认没有 TS 温度探头的电路；禁用 TS 检测与测量。 */
#define HAP_ESP32_AXP2101_TS_DISABLED ((hap_esp32_axp2101_ts_policy_t)1)

typedef struct {
  uint32_t size;
  uint32_t version;
  /* 点分段非空 Provider ID，最多 95 字节；create 深拷贝。 */
  const char *battery_provider_id;
  /* 借用已初始化的 ESP-IDF i2c_master_bus_handle_t；Owner 必须比 Adapter 长寿。
   * Adapter 只持有一个 0x34 device node。不得再让其他驱动访问同一 PMU。 */
  void *borrowed_i2c_bus_handle;
  uint32_t i2c_clock_hz; /* 1..400000 Hz。 */
  /* 1..UINT32_MAX-1 ms。每次平台调用的锁等待、随后整组 I/O 分别受此上限约束。 */
  uint32_t operation_timeout_ms;
  hap_esp32_axp2101_ts_policy_t ts_policy;
  /* 上述 EVENT 位图，0 表示不启用/消费 IRQ；不清除未选择的事件位。 */
  hap_esp32_axp2101_event_t event_mask;
} hap_esp32_axp2101_config_t;

#define HAP_ESP32_AXP2101_CONFIG_INITIALIZER(provider_id_, bus_)               \
  {(uint32_t)sizeof(hap_esp32_axp2101_config_t), HAP_ESP32_AXP2101_VERSION,     \
   (provider_id_), (bus_), UINT32_C(100000), UINT32_C(200),                   \
   HAP_ESP32_AXP2101_TS_PRESERVE, UINT32_C(0)}

/* 下列输出须用对应 INITIALIZER 初始化。读取成功才更新输出；未知电量为 -1，
 * 无效 ADC 的 valid=false/value=0。读操作不是硬件原子快照。 */
typedef struct {
  uint32_t size;
  uint32_t version;
  bool usb_present;
  bool usb_powering;
  bool battery_present;
  bool charge_enabled;
  /* PMU 电池方向：0 空闲、1 充电、2 放电、3 未知。 */
  uint32_t battery_state;
  /* 0 涓流、1 预充、2 恒流、3 恒压、4 完成、5 停止、6 未知。 */
  uint32_t charge_state;
  bool battery_mv_valid;
  uint16_t battery_mv;
  bool usb_mv_valid;
  uint16_t usb_mv;
  bool system_mv_valid;
  uint16_t system_mv;
  int16_t battery_percent; /* 0..100，-1 为未知。 */
  float chip_temperature_c; /* PMU 温度，非电池温度。 */
  bool dcdc1_enabled;
  uint16_t dcdc1_mv; /* 输出配置，非 ADC 实测。 */
  bool aldo1_enabled;
  uint16_t aldo1_mv; /* 输出配置，非 ADC 实测。 */
  bool input_current_limited;
  bool thermal_regulating;
} hap_esp32_axp2101_snapshot_t;
#define HAP_ESP32_AXP2101_SNAPSHOT_INITIALIZER                               \
  {(uint32_t)sizeof(hap_esp32_axp2101_snapshot_t), HAP_ESP32_AXP2101_VERSION,   \
   false, false, false, false, 3, 6, false, 0, false, 0, false, 0, -1,       \
   0.0f, false, 0, false, 0, false, false}

typedef struct {
  uint32_t size;
  uint32_t version;
  /* on: bit0 PWR、1 IRQ、2 VBUS、3 电池插入、4 电池恢复、5 EN。
   * off: bit0 PWR、1 软件、2 EN、3 VSYS欠压、4 VBUS过压、5 DCDC欠压、
   * 6 DCDC过压、7 芯片过热。与 MCU reset reason 独立。 */
  uint8_t on_flags;
  uint8_t off_flags;
} hap_esp32_axp2101_reason_t;
#define HAP_ESP32_AXP2101_REASON_INITIALIZER                                 \
  {(uint32_t)sizeof(hap_esp32_axp2101_reason_t), HAP_ESP32_AXP2101_VERSION, 0, 0}

typedef struct {
  uint32_t size;
  uint32_t version;
  uint16_t on_ms; /* 128、512、1000、2000。 */
  uint16_t off_ms; /* 4000、6000、8000、10000。 */
  bool hardware_shutdown; /* true 关机模式，false 禁用长按硬关机。 */
} hap_esp32_axp2101_key_config_t;
#define HAP_ESP32_AXP2101_KEY_CONFIG_INITIALIZER                             \
  {(uint32_t)sizeof(hap_esp32_axp2101_key_config_t), HAP_ESP32_AXP2101_VERSION, \
   128, 4000, false}

typedef struct {
  uint32_t size;
  uint32_t version;
  bool enabled;
  uint16_t current_ma; /* 0；100..200 步长25；300..1000 步长100。 */
  uint16_t target_mv; /* 4000、4100、4200、4350、4400，按实际电池规格选择。 */
  uint16_t precharge_ma; /* 0..200，步长25。 */
  uint16_t termination_ma; /* 0..200，步长25。 */
  bool termination_enabled;
} hap_esp32_axp2101_charge_config_t;
#define HAP_ESP32_AXP2101_CHARGE_CONFIG_INITIALIZER                          \
  {(uint32_t)sizeof(hap_esp32_axp2101_charge_config_t), HAP_ESP32_AXP2101_VERSION, \
   false, 0, 0, 0, 0, false}

typedef struct {
  uint32_t size;
  uint32_t version;
  uint16_t minimum_mv; /* 3880..5080，步长80。 */
  uint16_t maximum_ma; /* 100、500、900、1000、1500、2000。 */
} hap_esp32_axp2101_usb_config_t;
#define HAP_ESP32_AXP2101_USB_CONFIG_INITIALIZER                             \
  {(uint32_t)sizeof(hap_esp32_axp2101_usb_config_t), HAP_ESP32_AXP2101_VERSION, 0, 0}

typedef struct {
  uint32_t size;
  uint32_t version;
  uint8_t warning_percent; /* 5..20。 */
  uint8_t critical_percent; /* 0..15，须小于 warning；不会触发软件关机策略。 */
} hap_esp32_axp2101_low_battery_config_t;
#define HAP_ESP32_AXP2101_LOW_BATTERY_CONFIG_INITIALIZER                     \
  {(uint32_t)sizeof(hap_esp32_axp2101_low_battery_config_t),                  \
   HAP_ESP32_AXP2101_VERSION, 0, 0}

/* create 被动分配，不访问 PMU、不创建任务、不改变充电或供电。失败输出 NULL。 */
hap_status_t hap_esp32_bootstrap_axp2101_create(
    const hap_esp32_axp2101_config_t *config, hap_esp32_axp2101_t **out_pmu);
/* 可选，至多取一次；成功后 Facade 由调用者持有。先 start PMU，再按 Battery
 * Bootstrap start/activate；退出先 quiesce/stop Battery，再 stop PMU。
 * Facade 必须 destroy 后才能 destroy PMU；未取 Battery 也可独立控制 PMU。 */
hap_status_t hap_esp32_bootstrap_axp2101_take_battery(
    hap_esp32_axp2101_t *pmu, hap_battery_t **out_battery);
/* start 检查芯片身份，启用电池检测/ADC 与选定 IRQ，执行显式 TS 策略。
 * 不清已有 IRQ，不改变充电参数或电源轨；首次 ADC 启用后需等100ms再采样。
 * 失败可能部分写入，可重试 start 或 stop/destroy。 */
hap_status_t hap_esp32_bootstrap_axp2101_start(hap_esp32_axp2101_t *pmu);
/* 软件硬件访问屏障，不关闭 PMU/电源轨/充电或撤销已写入配置。Battery 未 stop
 * 时返回 INVALID_STATE。普通任务可并发调用读取/控制，共享同一锁；生命周期由
 * 唯一 Owner 串行执行，销毁前须停完所有外部调用者；不支持 ISR 调用。 */
hap_status_t hap_esp32_bootstrap_axp2101_stop(hap_esp32_axp2101_t *pmu);
/* 要求已 stop（或未 start）且已取 Facade 已 destroy。释放节点失败保留对象，
 * 此后只允许同一指针重试 destroy；成功后指针失效。始终不删除借用总线。 */
hap_status_t hap_esp32_bootstrap_axp2101_destroy(hap_esp32_axp2101_t *pmu);

hap_status_t hap_esp32_axp2101_read(hap_esp32_axp2101_t *pmu,
                                  hap_esp32_axp2101_snapshot_t *out);
hap_status_t hap_esp32_axp2101_read_reason(hap_esp32_axp2101_t *pmu,
                                         hap_esp32_axp2101_reason_t *out);
/* 读取后仅清除本次已读取且被 config.event_mask 选择的 IRQ。清除失败仍返回
 * 已读事件及错误，下一次可能重复；不会清除未读/未选择事件。读取失败输出不变。 */
hap_status_t hap_esp32_axp2101_read_events(hap_esp32_axp2101_t *pmu,
                                         hap_esp32_axp2101_event_t *out_events);
hap_status_t hap_esp32_axp2101_read_key(hap_esp32_axp2101_t *pmu,
                                      hap_esp32_axp2101_key_config_t *out);
/* 所有 configure/set 检查参数、执行有掩码写入并读回验证。不保证多寄存器原子性；
 * 失败后读取实际状态，不假定回滚。硬件断电不会等待软件清理。 */
hap_status_t hap_esp32_axp2101_configure_key(
    hap_esp32_axp2101_t *pmu, const hap_esp32_axp2101_key_config_t *config);
hap_status_t hap_esp32_axp2101_read_charge(hap_esp32_axp2101_t *pmu,
                                         hap_esp32_axp2101_charge_config_t *out);
/* 先停充，逐项写入读回，最后按 enabled 恢复；中途失败不恢复充电。 */
hap_status_t hap_esp32_axp2101_configure_charge(
    hap_esp32_axp2101_t *pmu, const hap_esp32_axp2101_charge_config_t *config);
hap_status_t hap_esp32_axp2101_set_charging(hap_esp32_axp2101_t *pmu, bool enabled);
hap_status_t hap_esp32_axp2101_read_usb(hap_esp32_axp2101_t *pmu,
                                      hap_esp32_axp2101_usb_config_t *out);
hap_status_t hap_esp32_axp2101_configure_usb(
    hap_esp32_axp2101_t *pmu, const hap_esp32_axp2101_usb_config_t *config);
hap_status_t hap_esp32_axp2101_read_low_battery(
    hap_esp32_axp2101_t *pmu, hap_esp32_axp2101_low_battery_config_t *out);
hap_status_t hap_esp32_axp2101_configure_low_battery(
    hap_esp32_axp2101_t *pmu, const hap_esp32_axp2101_low_battery_config_t *config);
/* ALDO1 具体连接什么由 Board 决定。mV 必须为500..3500、步长100；关闭时只改
 * 使能位，仍验证 mV 合法但不写电压。调用前由 Owner 停止该供电轨的消费者。 */
hap_status_t hap_esp32_axp2101_set_aldo1(hap_esp32_axp2101_t *pmu,
                                       bool enabled, uint16_t millivolts);
/* 单次软件关机命令不读回（可能立即掉电）。HAP_OK 仅证明命令写入成功，
 * 不能证明整板断电；调用前由产品停止外设/保存数据。MCU sleep 不属于此接口。 */
hap_status_t hap_esp32_axp2101_shutdown(hap_esp32_axp2101_t *pmu);

#ifdef __cplusplus
}
#endif
#endif
