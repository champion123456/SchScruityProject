/*
 * LED —— Product API 层：LED 状态控制
 *
 * Product 控制 LED 的唯一接口，支持静态颜色、闪烁和状态查询。
 */
#ifndef HAP_OUTPUT_LED_H
#define HAP_OUTPUT_LED_H

#include <stdint.h>

#include <hap/error.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_LED_STATE_VERSION UINT32_C(1)
#define HAP_LED_BLINK_CONFIG_VERSION UINT32_C(2)
#define HAP_LED_STATUS_VERSION UINT32_C(1)

/* 逻辑颜色和亮度均使用 0～10000，避免把物理 PWM 或像素位宽泄漏给 Product。 */
#define HAP_LED_VALUE_MAX UINT32_C(10000)

typedef struct hap_led hap_led_t;
typedef uint32_t hap_led_mode_t;

#define HAP_LED_MODE_OFF UINT32_C(1)
#define HAP_LED_MODE_SOLID UINT32_C(2)
#define HAP_LED_MODE_BLINK UINT32_C(3)
#define HAP_LED_MODE_FAULT UINT32_C(4)

typedef struct {
  uint32_t size;
  uint32_t version;
  uint32_t enabled;    /* 0=关闭，1=开启 */
  uint32_t brightness; /* 逻辑亮度，范围 0～HAP_LED_VALUE_MAX */
  uint32_t red;
  uint32_t green;
  uint32_t blue;
} hap_led_state_t;

#define HAP_LED_STATE_INITIALIZER                                             \
  {(uint32_t)sizeof(hap_led_state_t), HAP_LED_STATE_VERSION, UINT32_C(0),     \
   HAP_LED_VALUE_MAX, UINT32_C(0), UINT32_C(0), UINT32_C(0)}

/*
 * 闪烁在 on_state 和 OFF 之间切换。repeat_count=0 表示持续闪烁；正数表示
 * 完成指定数量的完整 ON/OFF 周期后自动恢复开始闪烁前的静态状态。
 */
typedef struct {
  uint32_t size;
  uint32_t version;
  hap_led_state_t on_state;
  uint32_t on_duration_ms;
  uint32_t off_duration_ms;
  uint32_t repeat_count;
} hap_led_blink_config_t;

#define HAP_LED_BLINK_CONFIG_INITIALIZER                                      \
  {(uint32_t)sizeof(hap_led_blink_config_t), HAP_LED_BLINK_CONFIG_VERSION,    \
   HAP_LED_STATE_INITIALIZER, UINT32_C(0), UINT32_C(0), UINT32_C(0)}

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_led_mode_t mode;
  hap_led_state_t steady_state;  /* Blink 结束时恢复的静态状态 */
  hap_led_state_t applied_state; /* 最近一次 Provider 确认写入的逻辑状态 */
  hap_status_t last_status;
} hap_led_status_t;

#define HAP_LED_STATUS_INITIALIZER                                            \
  {(uint32_t)sizeof(hap_led_status_t), HAP_LED_STATUS_VERSION,                \
   HAP_LED_MODE_OFF, HAP_LED_STATE_INITIALIZER, HAP_LED_STATE_INITIALIZER,    \
   HAP_OK}

/*
 * 修改接口可从普通任务并发调用，但不可从 ISR 或 LED Provider 回调中调用。
 * timeout_ms 必须为 1～UINT32_MAX-1。HAP_OK 表示目标 Provider 已完成写入；
 * 返回后该命令不会继续产生硬件写入。
 */
hap_status_t hap_led_set_state(hap_led_t *led, const hap_led_state_t *state,
                               uint32_t timeout_ms);
/* 同一 Runtime/控制器的 1～8 个不同 LED 一次提交；所有状态先校验。
 * Provider 必须支持整批单帧提交，否则返回 UNSUPPORTED，绝不退化逐灯写入。
 * 成功替换各成员的闪烁/静态状态；I/O 失败标记 FAULT，硬件状态可能未知。
 * 输入只借用到返回，入队后等待完成屏障，返回后无延迟写入。
 * 销毁须由 Owner 与调用者同步；同样禁止 ISR/Provider 回调调用。 */
#define HAP_LED_BATCH_MAX_COUNT UINT32_C(8)
typedef struct {
  hap_led_t *led;
  hap_led_state_t state;
} hap_led_state_update_t;
hap_status_t hap_led_set_states(const hap_led_state_update_t *updates,
                                uint32_t count, uint32_t timeout_ms);

hap_status_t hap_led_start_blink(hap_led_t *led,
                                 const hap_led_blink_config_t *config,
                                 uint32_t timeout_ms);
hap_status_t hap_led_stop_blink(hap_led_t *led, uint32_t timeout_ms);

/* 线程安全快照；调用方必须使用 HAP_LED_STATUS_INITIALIZER。 */
hap_status_t hap_led_get_status(const hap_led_t *led,
                                hap_led_status_t *out_status);

#ifdef __cplusplus
}
#endif

#endif
