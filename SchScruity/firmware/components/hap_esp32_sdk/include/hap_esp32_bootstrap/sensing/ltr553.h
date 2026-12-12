/*
 * ESP32 LTR-553ALS-WA —— 平台 Bootstrap 层：共享环境光与接近传感器。
 */
#ifndef HAP_ESP32_BOOTSTRAP_SENSING_LTR553_H
#define HAP_ESP32_BOOTSTRAP_SENSING_LTR553_H

#include <stdint.h>

#include <hap/error.h>
#include <hap/sensing/ambient_light.h>
#include <hap/sensing/proximity.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_ESP32_LTR553_CONFIG_VERSION UINT32_C(1)
#define HAP_ESP32_LTR553_I2C_ADDRESS UINT32_C(0x23)

typedef struct hap_esp32_ltr553 hap_esp32_ltr553_t;

typedef uint32_t hap_esp32_ltr553_als_gain_t;
#define HAP_ESP32_LTR553_ALS_GAIN_1X ((hap_esp32_ltr553_als_gain_t)1)
#define HAP_ESP32_LTR553_ALS_GAIN_2X ((hap_esp32_ltr553_als_gain_t)2)
#define HAP_ESP32_LTR553_ALS_GAIN_4X ((hap_esp32_ltr553_als_gain_t)4)
#define HAP_ESP32_LTR553_ALS_GAIN_8X ((hap_esp32_ltr553_als_gain_t)8)
#define HAP_ESP32_LTR553_ALS_GAIN_48X ((hap_esp32_ltr553_als_gain_t)48)
#define HAP_ESP32_LTR553_ALS_GAIN_96X ((hap_esp32_ltr553_als_gain_t)96)

typedef struct {
  uint32_t size;
  uint32_t version;
  /*
   * 点分段 Provider ID；两者均必填、互不相同且最长 95 字节。每段仅允许
   * ASCII 字母、数字、下划线或连字符，首尾及相邻位置不得出现点。
   */
  const char *ambient_light_provider_id;
  const char *proximity_provider_id;
  /*
   * 已初始化的 ESP-IDF i2c_master_bus_handle_t，以 void * 形式借用。
   * Adapter 只添加并删除自己的 0x23 设备节点，从不删除该总线。
   */
  void *borrowed_i2c_bus_handle;
  /* 设备节点时钟，合法范围为 1～400000 Hz。 */
  uint32_t i2c_clock_hz;
  /* 单次寄存器事务的有限等待上限，合法范围为 1～UINT32_MAX-1 ms。 */
  uint32_t operation_timeout_ms;
  /* 仅允许 1x、2x、4x、8x、48x 或 96x。 */
  hap_esp32_ltr553_als_gain_t als_gain;
  /* 仅允许 50/100/150/200/250/300/350/400 ms。 */
  uint32_t als_integration_time_ms;
  /* 仅允许 50/100/200/500/1000/2000 ms，且不得小于积分时间。 */
  uint32_t als_measurement_rate_ms;
  /*
   * 传感器表面照度的定点校准比例，1000000 表示 1.0x，合法范围为
   * 1～UINT32_MAX ppm。外壳、盖板或玻璃造成的光学衰减必须由具体整机
   * 结构通过 HIL 标定后配置，通用 Adapter 不硬编码某块开发板的系数。
   */
  uint32_t als_calibration_scale_ppm;
  /* 仅允许 10/50/70/100/200/500/1000/2000 ms。 */
  uint32_t ps_measurement_rate_ms;
  /*
   * 0～2047 原始计数仅用于平台迟滞，不进入通用 Proximity API；必须满足
   * 0 <= ps_clear_threshold < ps_near_threshold <= 2047。
   */
  uint32_t ps_near_threshold;
  uint32_t ps_clear_threshold;
} hap_esp32_ltr553_config_t;

/*
 * 采用 M5Stack LTR55X 官方默认测量参数：ALS 1x/100ms/500ms，
 * PS 100ms；PS 阈值必须由具体整机结构和遮光件实测后显式提供。
 */
#define HAP_ESP32_LTR553_CONFIG_INITIALIZER(                                 \
    ambient_provider_id_, proximity_provider_id_, borrowed_bus_,             \
    near_threshold_, clear_threshold_)                                       \
  {(uint32_t)sizeof(hap_esp32_ltr553_config_t),                              \
   HAP_ESP32_LTR553_CONFIG_VERSION, (ambient_provider_id_),                  \
   (proximity_provider_id_), (borrowed_bus_), UINT32_C(100000),              \
   UINT32_C(200), HAP_ESP32_LTR553_ALS_GAIN_1X, UINT32_C(100),               \
   UINT32_C(500), UINT32_C(1000000), UINT32_C(100), (near_threshold_),        \
   (clear_threshold_)}

/*
 * create 只分配软件对象并包装借用总线，不访问传感器。两个 Facade 可按任意
 * 顺序各取一次，并分别执行完整生命周期；共享 Backend 在最后一个通道停止时
 * 才进入全待机。所有已取 Facade 必须先 destroy，随后才能 destroy Adapter。
 */
hap_status_t hap_esp32_bootstrap_ltr553_create(
    const hap_esp32_ltr553_config_t *config,
    hap_esp32_ltr553_t **out_ltr553);
hap_status_t hap_esp32_bootstrap_ltr553_take_ambient_light(
    hap_esp32_ltr553_t *ltr553,
    hap_ambient_light_t **out_ambient_light);
hap_status_t hap_esp32_bootstrap_ltr553_take_proximity(
    hap_esp32_ltr553_t *ltr553, hap_proximity_t **out_proximity);
/*
 * 所有已取 Facade 未先 destroy 时返回 HAP_ERROR_INVALID_STATE，Adapter 保持
 * 有效。释放 0x23 device node 失败时返回底层错误并保留 Adapter；此后仅允许
 * 用同一指针重试 destroy。重试成功后 Adapter 失效。借用的 I2C bus 在任何
 * 路径均不删除。
 */
hap_status_t hap_esp32_bootstrap_ltr553_destroy(
    hap_esp32_ltr553_t *ltr553);

#ifdef __cplusplus
}
#endif

#endif
