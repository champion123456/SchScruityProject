/*
 * InputAction Mapper —— 手势到产品动作的翻译器
 *
 * == 它是什么 ==
 *
 * InputAction Mapper 是硬件世界和产品世界之间的桥梁。它维护一张声明式的
 * 映射表（Mapping Table），告诉系统"当某个按钮上发生了某种手势时，应该产生
 * 什么产品动作"。
 *
 *   硬件侧（Gesture 产生）          产品侧（Product 消费）
 *   ─────────────────────          ─────────────────────
 *   button.primary                 interaction.primary
 *   + short_press                  → 如"确认/选择"
 *   + COMPLETED
 *
 *   button.primary                 interaction.cancel
 *   + long_press                   → 如"取消/返回"
 *   + BEGAN
 *
 * Product 代码只看 action_id（如 "interaction.primary"），不知道这个动作来自
 * 哪个按钮、是短按还是长按、用的是 GPIO 还是电容触摸。这就是框架实现的解耦：
 * 换一种硬件输入方式，只需改映射表，Product 一行都不用改。
 *
 * == 数据流 ==
 *
 *   ButtonGesture 产生手势事件
 *       ↓
 *   process_gesture_internal()  ← 在 InputRuntime 唯一任务中同步调用
 *       ↓
 *   遍历映射表，找到第一个匹配的条目（first-match-wins）
 *       ↓
 *   分配一个新的 event_id（从 Runtime 共享的分配器借号）
 *       ↓
 *   构造 hap_input_action_event_t，同步调用 Product handler
 *       ↓
 *   Product 根据 action_id 执行产品逻辑
 *
 * 整条链路在 InputRuntime 的同一个线程中同步完成，没有异步队列，没有事件总线。
 * 如果没有任何映射匹配，手势事件被静默丢弃（返回 HAP_OK，不调用 handler）。
 *
 * == 映射表是纯数据 ==
 *
 * 映射表（hap_input_action_mapping_t 数组）是静态常量数据，不包含函数指针或
 * 运行时状态。Mapper 在 create 时深拷贝所有字符串到自有内存，之后不再依赖
 * 调用方的栈数据。Product Composition 可以直接定义并传入这张映射表，不依赖
 * Framework 内部配置格式。
 *
 * Mapper 不持有 Product Handler 或 Action Catalog。它只把 Gesture 翻译为已经由
 * Action Sink 声明的 Action，并在 Input Runtime 上下文中同步交给该 Sink。
 */

#ifndef HAP_BOOTSTRAP_INPUT_ACTION_MAPPER_H
#define HAP_BOOTSTRAP_INPUT_ACTION_MAPPER_H

#include <stdint.h>

#include <hap/error.h>
#include <hap/input/action.h>
#include <hap/input/types.h>
#include <hap_bootstrap/input/runtime.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_INPUT_ACTION_MAPPING_VERSION UINT32_C(1)
#define HAP_INPUT_ACTION_MAPPER_CONFIG_VERSION UINT32_C(1)

typedef struct hap_input_action_mapper hap_input_action_mapper_t;

/*
 * 一条映射规则：定义"硬件手势 → 产品动作"的翻译。
 *
 * 左半边（source_*）描述硬件侧的输入：哪个按钮、什么手势、什么阶段。
 * 右半边（action_*）描述产品侧的输出：产生什么动作、什么阶段。
 *
 * 示例：
 *   { button_id="button.primary", gesture_id="short_press", phase=COMPLETED,
 *     action_id="interaction.primary",                    phase=TRIGGERED }
 *   含义：button.primary 上短按完成时，触发 interaction.primary 动作。
 */
typedef struct {
  uint32_t size;
  uint32_t version;
  const char *source_button_id;  /* 硬件侧：逻辑按钮 ID，如 "button.primary" */
  const char *source_gesture_id; /* 硬件侧：手势 ID，如 "short_press"、"long_press" */
  hap_input_phase_t source_phase; /* 硬件侧：手势阶段，如 COMPLETED（短按完成）、
                                     BEGAN（长按开始） */
  const char *action_id;         /* 产品侧：动作 ID，如 "interaction.primary" */
  hap_input_phase_t action_phase; /* 产品侧：动作阶段，通常为 TRIGGERED（瞬时触发） */
} hap_input_action_mapping_t;

#define HAP_INPUT_ACTION_MAPPING_INITIALIZER(                                  \
    source_button_id_, source_gesture_id_, source_phase_, action_id_,          \
    action_phase_)                                                             \
  {(uint32_t)sizeof(hap_input_action_mapping_t),                               \
   HAP_INPUT_ACTION_MAPPING_VERSION,                                           \
   (source_button_id_),                                                        \
   (source_gesture_id_),                                                       \
   (source_phase_),                                                            \
   (action_id_),                                                               \
   (action_phase_)}

/*
 * Mapper 配置：告诉 Mapper "我是谁"以及"用哪张映射表"。
 *
 * source_capability_id 是 Mapper 自身的标识（如 "hap.input.action.mapper"），
 * 会出现在下游 Action Event 的 source_capability_id 字段中，用于追溯事件来源。
 *
 * mappings 指向一个静态映射表数组，mapping_count 是数组长度。create 时会深拷贝
 * 所有字符串，config 和映射表本身可以是栈上的临时数据。
 */
typedef struct {
  uint32_t size;
  uint32_t version;
  const char *source_capability_id;            /* Mapper 的能力标识 */
  const hap_input_action_mapping_t *mappings;  /* 映射表数组（借用，create 时深拷贝） */
  uint32_t mapping_count;                      /* 映射表条目数 */
} hap_input_action_mapper_config_t;

#define HAP_INPUT_ACTION_MAPPER_CONFIG_INITIALIZER(source_capability_id_,      \
                                                   mappings_, mapping_count_)  \
  {(uint32_t)sizeof(hap_input_action_mapper_config_t),                         \
   HAP_INPUT_ACTION_MAPPER_CONFIG_VERSION, (source_capability_id_),            \
   (mappings_), (mapping_count_)}

/*
 * ── Mapper 生命周期 ──
 *
 * create：
 *   - 借用 Runtime 的 event_id 分配器和 Action Sink
 *   - 深拷贝 config 中的字符串和映射表到自有内存
 *   - 验证所有目标 Action 已在 Sink Catalog 中声明
 *
 * start：
 *   - 进入 RUNNING 状态，开始接受手势事件
 *   - 要求借用的 Action Sink 已经 RUNNING
 *   - 支持从 STOPPED 重新 start
 *
 * stop：
 *   - 进入 STOPPED 状态，后续手势事件返回 INVALID_STATE 被拒绝
 *   - 必须在 InputRuntime 已停止、回调屏障已形成后调用
 *   - 因为整个 Mapper 只运行在 Runtime 唯一任务中，无需内部锁
 *
 * destroy：
 *   - 释放所有自有内存（深拷贝的来源字符串和映射表）
 *   - 只接受 CREATED 或 STOPPED 状态
 *   - 要求 Input Runtime 已处于 CREATED 或 STOPPED，确保队列不再引用 Mapper
 *   - 不释放借用的 Runtime event_id 分配器（所有权在 Runtime）
 */
hap_status_t hap_bootstrap_input_action_mapper_create(
    hap_input_runtime_t *runtime, hap_input_action_t *action,
    const hap_input_action_mapper_config_t *config,
    hap_input_action_mapper_t **out_mapper);
hap_status_t hap_bootstrap_input_action_mapper_start(
    hap_input_action_mapper_t *mapper);
hap_status_t hap_bootstrap_input_action_mapper_stop(
    hap_input_action_mapper_t *mapper);
hap_status_t hap_bootstrap_input_action_mapper_destroy(
    hap_input_action_mapper_t *mapper);

#ifdef __cplusplus
}
#endif

#endif
