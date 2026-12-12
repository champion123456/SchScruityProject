#ifndef HAP_INPUT_BUTTON_GESTURE_H
#define HAP_INPUT_BUTTON_GESTURE_H

/*
 * ButtonGesture 把完整按钮库或产品扩展识别的手势统一成稳定语义，
 * 再交给 InputAction。Framework 不内置按键采样、消抖或标准手势算法；
 * Composition 通过 Gesture Provider SPI 选择平台或用户实现。
 *
 * 本文件只定义“手势是什么”以及查询接口，不负责选择或创建
 * Provider，也不暴露 GPIO、消抖、长按阈值等实现配置。
 */

#include <stdint.h>

#include <hap/error.h>
#include <hap/input/types.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_BUTTON_GESTURE_DESCRIPTOR_VERSION UINT32_C(1)
#define HAP_BUTTON_GESTURE_EVENT_VERSION UINT32_C(2)

/* 通用手势 ID，可直接写入 InputAction 映射表。Provider 声明自己支持的子集。 */
#define HAP_BUTTON_GESTURE_ID_HOLD "hold"              /* 按住期间 */
#define HAP_BUTTON_GESTURE_ID_SHORT_PRESS "short_press" /* 短按完成 */
#define HAP_BUTTON_GESTURE_ID_DOUBLE_PRESS "double_press" /* 双击完成 */
#define HAP_BUTTON_GESTURE_ID_MULTIPLE_PRESS "multiple_press" /* 多击完成 */
#define HAP_BUTTON_GESTURE_ID_LONG_PRESS "long_press"   /* 达到长按阈值 */

/* 不透明句柄：Product 可以查询能力，但看不到状态机内部数据。 */
typedef struct hap_button_gesture hap_button_gesture_t;

/* supported_phases 使用的位掩码类型，不是单次事件的 phase 值。 */
typedef uint32_t hap_button_gesture_phase_flags_t;

#define HAP_BUTTON_GESTURE_PHASE_FLAG_BEGAN (UINT32_C(1) << 0)
#define HAP_BUTTON_GESTURE_PHASE_FLAG_ENDED (UINT32_C(1) << 1)
#define HAP_BUTTON_GESTURE_PHASE_FLAG_COMPLETED (UINT32_C(1) << 2)
#define HAP_BUTTON_GESTURE_PHASE_FLAG_CANCELLED (UINT32_C(1) << 3)
#define HAP_BUTTON_GESTURE_PHASE_FLAG_REPEATED (UINT32_C(1) << 4)
#define HAP_BUTTON_GESTURE_PHASE_FLAG_ALL                                      \
  (HAP_BUTTON_GESTURE_PHASE_FLAG_BEGAN | HAP_BUTTON_GESTURE_PHASE_FLAG_ENDED | \
   HAP_BUTTON_GESTURE_PHASE_FLAG_COMPLETED |                                   \
   HAP_BUTTON_GESTURE_PHASE_FLAG_CANCELLED |                                   \
   HAP_BUTTON_GESTURE_PHASE_FLAG_REPEATED)

/* 描述 Gesture 实例支持的某一种手势及其可能产生的阶段。 */
typedef struct {
  uint32_t size;    /* 调用方结构体大小，用于 ABI 兼容检查 */
  uint32_t version; /* 调用方期望的结构体版本 */
  const char *gesture_id; /* 借用字符串，由 Gesture 实例持有 */
  hap_button_gesture_phase_flags_t supported_phases; /* 该手势可能出现的阶段 */
} hap_button_gesture_descriptor_t;

#define HAP_BUTTON_GESTURE_DESCRIPTOR_INITIALIZER                              \
  {(uint32_t)sizeof(hap_button_gesture_descriptor_t),                          \
   HAP_BUTTON_GESTURE_DESCRIPTOR_VERSION, NULL, UINT32_C(0)}

/*
 * Gesture Event 由 Framework 在 Provider emit 时分配 event_id。数组、
 * 字符串和事件本身均为借用，只在同步处理调用返回前有效。
 */
typedef struct {
  uint32_t size;    /* 事件结构体大小 */
  uint32_t version; /* 事件结构体版本 */
  hap_input_event_id_t event_id; /* 本次 Runtime Generation 内全局唯一 */
  const char *gesture_id; /* hold / short_press / double_press 等 */
  hap_input_phase_t phase; /* BEGAN / ENDED / COMPLETED / REPEATED / CANCELLED */
  const char *const *source_button_ids; /* 参与该手势的逻辑按钮 ID */
  uint32_t source_button_count;
  const char *primary_button_id; /* 单按钮手势就是该按钮 ID */
  uint32_t press_count; /* 单次按压为 1，双击为 2，多击为实际次数 */
  uint64_t started_at_us;  /* 首次按下的单调时钟时间，单位微秒 */
  uint64_t occurred_at_us; /* 当前阶段发生的单调时钟时间，单位微秒 */
  uint64_t duration_us;    /* occurred_at_us - started_at_us */
  hap_status_t status; /* 只有 CANCELLED 可以为非 HAP_OK */
} hap_button_gesture_event_t;

/*
 * ButtonGesture 由 Bootstrap 创建和维护。普通 Product 只消费 InputAction，
 * 不订阅 Gesture；Provider 的唯一输出在同一个 Input Runtime 上下文中
 * 同步送入 Gesture-to-Action Mapper，再进入独立 Action Sink，因此本接口不提供
 * 订阅 Token 或独立事件队列。
 *
 * 调用方必须使用 HAP_BUTTON_GESTURE_DESCRIPTOR_INITIALIZER（或完全等价的
 * 初始化）。实现验证 size/version 后先清零输出，再恢复 size/version 并填充
 * 结果。index 超出 [0, count) 返回 HAP_ERROR_NOT_FOUND。
 */
hap_status_t hap_button_gesture_get_count(const hap_button_gesture_t *gesture,
                                          uint32_t *out_count);
hap_status_t hap_button_gesture_get_descriptor(
    const hap_button_gesture_t *gesture, uint32_t index,
    hap_button_gesture_descriptor_t *out_descriptor);

#ifdef __cplusplus
}
#endif

#endif
