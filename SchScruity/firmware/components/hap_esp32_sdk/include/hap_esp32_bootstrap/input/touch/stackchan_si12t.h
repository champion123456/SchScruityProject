/*
 * StackChan Si12T Raw Touch Provider —— ESP32 Composition 配置契约。
 * 将机身顶部三分区电容触摸条适配成通用 Touch Provider SPI。
 */
#ifndef HAP_ESP32_BOOTSTRAP_INPUT_TOUCH_STACKCHAN_SI12T_H
#define HAP_ESP32_BOOTSTRAP_INPUT_TOUCH_STACKCHAN_SI12T_H

#include <stddef.h>
#include <stdint.h>

#include <hap/error.h>
#include <hap_extension/input/touch/provider.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_ESP32_STACKCHAN_SI12T_TOUCH_CONFIG_VERSION UINT32_C(1)

#define HAP_ESP32_STACKCHAN_SI12T_I2C_ADDRESS UINT32_C(0x68)
#define HAP_ESP32_STACKCHAN_SI12T_DEFAULT_I2C_CLOCK_HZ UINT32_C(100000)
#define HAP_ESP32_STACKCHAN_SI12T_DEFAULT_OPERATION_TIMEOUT_MS UINT32_C(100)
#define HAP_ESP32_STACKCHAN_SI12T_DEFAULT_POLL_PERIOD_MS UINT32_C(50)
#define HAP_ESP32_STACKCHAN_SI12T_DEFAULT_CALIBRATION_DELAY_MS UINT32_C(200)
#define HAP_ESP32_STACKCHAN_SI12T_DEFAULT_LOGICAL_WIDTH UINT32_C(201)
#define HAP_ESP32_STACKCHAN_SI12T_DEFAULT_SENSITIVITY_CODE UINT32_C(3)
#define HAP_ESP32_STACKCHAN_SI12T_DEFAULT_TOUCH_THRESHOLD UINT32_C(1)
#define HAP_ESP32_STACKCHAN_SI12T_DEFAULT_TASK_STACK_SIZE_BYTES UINT32_C(4096)
#define HAP_ESP32_STACKCHAN_SI12T_DEFAULT_TASK_PRIORITY UINT32_C(5)
#define HAP_ESP32_STACKCHAN_SI12T_TASK_CORE_NO_AFFINITY INT32_C(-1)

/*
 * Si12T 固定使用 7-bit 地址 0x68，并借用 Composition 已创建的 ESP-IDF
 * i2c_master_bus_handle_t。Provider 只拥有自己加入该总线的 device node。
 */
typedef struct {
  uint32_t size;
  uint32_t version;
  const char *provider_id;       /* 非空稳定 ID，create 时拷贝 */
  void *borrowed_i2c_bus_handle; /* 借用至 Provider destroy */
  uint32_t i2c_clock_hz;         /* 1..400000，Si12T device node 的 SCL 频率 */
  uint32_t operation_timeout_ms; /* 1..UINT32_MAX-1，单次 I2C 事务超时 */
  uint32_t poll_period_ms;       /* 1..UINT32_MAX-1，Output1 轮询周期 */
  uint32_t calibration_delay_ms; /* 1..UINT32_MAX-1，首次读取前等待时间 */
  uint32_t logical_width;        /* >=3，三个分区映射到 [0, logical_width) */
  uint32_t reverse_x;            /* 非零则交换 front/back 方向 */
  uint32_t sensitivity_code;     /* 0..15，写入每个通道的四位灵敏度码 */
  uint32_t touch_threshold;      /* 1..3，低于该强度的分区不参与触点定位 */
  uint32_t task_stack_size_bytes; /* >=2048 */
  uint32_t task_priority;         /* 1..configMAX_PRIORITIES-1 */
  int32_t task_core_affinity; /* -1 或当前 Target 的有效 Core ID */
} hap_esp32_stackchan_si12t_touch_config_t;

#define HAP_ESP32_STACKCHAN_SI12T_TOUCH_CONFIG_INITIALIZER(                  \
    provider_id_, borrowed_i2c_bus_handle_)                                  \
  {(uint32_t)sizeof(hap_esp32_stackchan_si12t_touch_config_t),               \
   HAP_ESP32_STACKCHAN_SI12T_TOUCH_CONFIG_VERSION, (provider_id_),           \
   (borrowed_i2c_bus_handle_),                                               \
   HAP_ESP32_STACKCHAN_SI12T_DEFAULT_I2C_CLOCK_HZ,                           \
   HAP_ESP32_STACKCHAN_SI12T_DEFAULT_OPERATION_TIMEOUT_MS,                   \
   HAP_ESP32_STACKCHAN_SI12T_DEFAULT_POLL_PERIOD_MS,                         \
   HAP_ESP32_STACKCHAN_SI12T_DEFAULT_CALIBRATION_DELAY_MS,                   \
   HAP_ESP32_STACKCHAN_SI12T_DEFAULT_LOGICAL_WIDTH, UINT32_C(0),             \
   HAP_ESP32_STACKCHAN_SI12T_DEFAULT_SENSITIVITY_CODE,                       \
   HAP_ESP32_STACKCHAN_SI12T_DEFAULT_TOUCH_THRESHOLD,                        \
   HAP_ESP32_STACKCHAN_SI12T_DEFAULT_TASK_STACK_SIZE_BYTES,                  \
   HAP_ESP32_STACKCHAN_SI12T_DEFAULT_TASK_PRIORITY,                          \
   HAP_ESP32_STACKCHAN_SI12T_TASK_CORE_NO_AFFINITY}

/*
 * 创建单触点、3×1 逻辑 Surface 的轮询 Provider。CH3/CH2/CH1 分别表示
 * front/middle/back；强度只用于定位，不作为 pressure 上报。configure 必须
 * 使用 logical_width × 1、requested_contact_count=1。
 *
 * create 只分配软件对象并包装借用总线，不访问 0x68。start 配置并校准
 * Si12T；activate 后才开始投递 DOWN/MOVE/UP。read 失败会取消活跃触点，
 * 并在读到真实全零之前拒绝重新建点。
 *
 * Provider 是 0x68 的唯一 Owner，不能与 M5Stack BSP 或其他 Si12T 驱动
 * 同时访问。destroy 只删除 Provider 加入的 device node，绝不删除借用总线；
 * device node 删除失败时保留 Provider 上下文，调用方可用同一指针重试。
 */
hap_status_t hap_esp32_bootstrap_stackchan_si12t_touch_provider_create(
    const hap_esp32_stackchan_si12t_touch_config_t *config,
    hap_touch_provider_t **out_provider);

#ifdef __cplusplus
}
#endif

#endif
