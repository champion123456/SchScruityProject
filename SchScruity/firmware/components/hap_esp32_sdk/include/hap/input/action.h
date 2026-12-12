/*
 * Input Action —— Product API 层：产品动作目录与事件消费
 *
 * 定义 Product 可消费的动作语义（如 interaction.primary、voice.wake）、
 * 动作事件、唯一 Product Handler 和外部 Source 的 Ingress 提交接口。
 */
#ifndef HAP_INPUT_ACTION_H
#define HAP_INPUT_ACTION_H

#include <stddef.h>
#include <stdint.h>

#include <hap/error.h>
#include <hap/input/types.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ABI 版本号：当结构体布局发生不兼容变更时递增，调用方用来校验版本是否匹配 */
#define HAP_INPUT_ACTION_DESCRIPTOR_VERSION UINT32_C(1)
#define HAP_INPUT_ACTION_EVENT_VERSION UINT32_C(1)
#define HAP_INPUT_ACTION_HANDLER_CONFIG_VERSION UINT32_C(1)
#define HAP_INPUT_ACTION_SUBMISSION_VERSION UINT32_C(1)

/* 预定义的动作标识符，描述产品语义而非硬件细节 */
#define HAP_INPUT_ACTION_ID_INTERACTION_PRIMARY                                \
  "interaction.primary" /* 主交互动作（如确认/触发） */
#define HAP_INPUT_ACTION_ID_INTERACTION_CANCEL                                 \
  "interaction.cancel" /* 取消交互动作 */
#define HAP_INPUT_ACTION_ID_VOICE_WAKE                                         \
  "voice.wake" /* 语音唤醒动作 */
#define HAP_INPUT_ACTION_ID_NETWORK_REPROVISION                                \
  "network.reprovision" /* 退出当前 STA 并重新进入配网 */

/* 不透明前向声明：Product 代码只通过指针操作此类型，不能看到内部结构 */
typedef struct hap_input_action hap_input_action_t;
typedef struct hap_input_action_ingress hap_input_action_ingress_t;

/*
 * 阶段标志位：用位掩码表示一个动作支持哪些阶段，多个阶段可以用 | 组合。
 * 例如支持 TRIGGERED + BEGAN + ENDED：
 *   flags = FLAG_TRIGGERED | FLAG_BEGAN | FLAG_ENDED;
 * 判断是否包含某个阶段：
 *   if (flags & FLAG_BEGAN) { ... }
 */
typedef uint32_t hap_input_action_phase_flags_t;

#define HAP_INPUT_ACTION_PHASE_FLAG_TRIGGERED                                  \
  (UINT32_C(1) << 0) /* 第 0 位：瞬时触发 */
#define HAP_INPUT_ACTION_PHASE_FLAG_BEGAN (UINT32_C(1) << 1) /* 第 1 位：开始 \
                                                              */
#define HAP_INPUT_ACTION_PHASE_FLAG_ENDED (UINT32_C(1) << 2) /* 第 2 位：结束 \
                                                              */
#define HAP_INPUT_ACTION_PHASE_FLAG_REPEATED                                   \
  (UINT32_C(1) << 3) /* 第 3 位：重复 */
#define HAP_INPUT_ACTION_PHASE_FLAG_CANCELLED                                  \
  (UINT32_C(1) << 4) /* 第 4 位：取消 */
#define HAP_INPUT_ACTION_PHASE_FLAG_ALL                                        \
  (HAP_INPUT_ACTION_PHASE_FLAG_TRIGGERED | HAP_INPUT_ACTION_PHASE_FLAG_BEGAN | \
   HAP_INPUT_ACTION_PHASE_FLAG_ENDED | HAP_INPUT_ACTION_PHASE_FLAG_REPEATED |  \
   HAP_INPUT_ACTION_PHASE_FLAG_CANCELLED)

/* 动作描述符：描述一个动作"是什么"，由框架在查询时填充 */
typedef struct {
  uint32_t size;         /* 结构体大小，调用方在查询前必须填
                            sizeof(hap_input_action_descriptor_t) */
  uint32_t version;      /* 结构体版本，调用方在查询前必须填
                            HAP_INPUT_ACTION_DESCRIPTOR_VERSION */
  const char *action_id; /* 动作标识符，如
                            "interaction.primary"，指针由框架持有，不可 free */
  hap_input_action_phase_flags_t
      supported_phases; /* 该动作支持哪些阶段的位掩码 */
  /*
   * 是否支持 REPEATED：0 = 否，1 = 是。必须与 supported_phases 是否包含
   * HAP_INPUT_ACTION_PHASE_FLAG_REPEATED 保持一致；不一致时 create 返回
   * HAP_ERROR_INVALID_ARGUMENT。
   */
  uint32_t repeatable;
} hap_input_action_descriptor_t;

/* 查询输出必须用该宏（或完全等价的初始化）初始化。 */
#define HAP_INPUT_ACTION_DESCRIPTOR_INITIALIZER                                \
  {(uint32_t)sizeof(hap_input_action_descriptor_t),                            \
   HAP_INPUT_ACTION_DESCRIPTOR_VERSION, NULL, UINT32_C(0), UINT32_C(0)}

/* Composition 声明 Action Catalog 时使用；create 会深拷贝 action_id。 */
#define HAP_INPUT_ACTION_DESCRIPTOR_CONFIG_INITIALIZER(                        \
    action_id_, supported_phases_, repeatable_)                               \
  {(uint32_t)sizeof(hap_input_action_descriptor_t),                            \
   HAP_INPUT_ACTION_DESCRIPTOR_VERSION, (action_id_), (supported_phases_),     \
   (repeatable_)}

/* 动作事件：当一个输入动作发生时，框架通过回调传递此结构 */
typedef struct {
  uint32_t size;                 /* 结构体大小 */
  uint32_t version;              /* 结构体版本 */
  hap_input_event_id_t event_id; /* 本次 Runtime Generation 内全局唯一 */
  const char *action_id;         /* 触发此事件的动作标识符，指针由框架持有 */
  hap_input_phase_t phase;       /* 当前阶段（BEGAN / ENDED / TRIGGERED 等） */
  uint64_t occurred_at_us;       /* 事件发生的时间戳，单位微秒 */
  const char
      *source_capability_id; /* 产生此事件的能力模块标识符，指针由框架持有 */
  hap_input_event_id_t source_event_id; /* 直接触发本 Action 的上游事件 ID */
} hap_input_action_event_t;

/*
 * 产品动作处理函数。
 * event 及其引用的字符串均为借用（borrowed），处理函数返回后不可再访问。
 * 处理函数运行在共享 Input Runtime 的执行上下文中，必须快速返回；不得无限等待
 * 或形成跨执行上下文的循环依赖。调用具有同步完成语义的 Product API 时必须使用
 * 有限超时，并把最坏耗时计入 Input Runtime 的容量与响应延迟。
 */
typedef void (*hap_input_action_handler_fn)(
    void *user_data, const hap_input_action_event_t *event);

/* 唯一产品处理器配置。InputAction 不是多订阅者事件总线。 */
typedef struct {
  uint32_t size;                       /* 结构体大小 */
  uint32_t version;                    /* 结构体版本 */
  hap_input_action_handler_fn handler; /* 产品动作处理函数，不可为 NULL */
  void *user_data;                     /* 传给处理函数的上下文，可为 NULL */
} hap_input_action_handler_config_t;

/* 处理器配置必须用该宏初始化，避免新增字段被调用方遗漏。 */
#define HAP_INPUT_ACTION_HANDLER_CONFIG_INITIALIZER(handler_, user_data_)      \
  {(uint32_t)sizeof(hap_input_action_handler_config_t),                        \
   HAP_INPUT_ACTION_HANDLER_CONFIG_VERSION, (handler_), (user_data_)}

/*
 * ── 查询接口 ──
 *
 * InputAction Sink 由框架 Bootstrap 创建、配置、启停和销毁。Composition 在启动
 * 输入流水线前把 Product handler 连接到该句柄；Product 不构造或销毁能力。
 * 调用方必须用 HAP_INPUT_ACTION_DESCRIPTOR_INITIALIZER（或完全等价的方式）
 * 初始化输出结构。size/version 必须是实现明确支持的精确组合；版本不支持时
 * 返回 HAP_ERROR_UNSUPPORTED，大小不足或与版本不匹配时返回
 * HAP_ERROR_INVALID_ARGUMENT。
 *
 * 实现验证 size/version 后，必须先将该版本定义的全部输出字节清零，再恢复
 * size/version 并填充结果。因此后续即使返回 NOT_FOUND 等错误，输出中除
 * size/version 外仍保持确定性的零值默认状态。
 * index 超出 [0, count) 范围时返回 HAP_ERROR_NOT_FOUND。
 */
hap_status_t hap_input_action_get_count(const hap_input_action_t *action,
                                        uint32_t *out_count);
hap_status_t
hap_input_action_get_descriptor(const hap_input_action_t *action,
                                uint32_t index,
                                hap_input_action_descriptor_t *out_descriptor);

/*
 * ── 唯一产品处理器接口 ──
 *
 * 一份固件只有一个 Product 状态机直接消费 InputAction，因此本能力只允许配置
 * 一个 handler，并同步投递完整动作生命周期，不提供多订阅、阶段过滤或中间队列。
 *
 * config 必须使用 HAP_INPUT_ACTION_HANDLER_CONFIG_INITIALIZER（或完全等价的
 * 方式）初始化。size/version 必须是实现支持的精确组合，handler 不可为 NULL。
 * 重复设置返回 HAP_ERROR_ALREADY_EXISTS；clear_handler 在未设置时也是幂等成功。
 *
 * set/clear 只能由 Composition Owner 在 InputAction 未运行时调用。Composition
 * 必须先停止共享 Input Runtime，形成整个输入流水线的回调屏障，再停止、清理
 * InputAction。handler 不得无限等待或形成循环依赖，也禁止操作本能力的生命周期。
 */
hap_status_t
hap_input_action_set_handler(hap_input_action_t *action,
                             const hap_input_action_handler_config_t *config);
hap_status_t hap_input_action_clear_handler(hap_input_action_t *action);

/*
 * 外部低频语义 Source 提交给 Product Action 流程的强类型值。V1 只接受
 * Action ID 和 Phase：occurred_at_us 由 Input Runtime 在接管前读取单调时钟，
 * source_event_id 固定为 HAP_INPUT_EVENT_ID_INVALID。
 */
typedef struct {
  uint32_t size;
  uint32_t version;
  const char *action_id;
  hap_input_phase_t phase;
} hap_input_action_submission_t;

#define HAP_INPUT_ACTION_SUBMISSION_INITIALIZER(action_id_, phase_)           \
  {(uint32_t)sizeof(hap_input_action_submission_t),                            \
   HAP_INPUT_ACTION_SUBMISSION_VERSION, (action_id_), (phase_)}

/*
 * 非阻塞提交到 Ingress 绑定的现有 Input Runtime。HAP_OK 只表示 Runtime 已
 * 接管 Action（accepted），不表示 Product Handler 或硬件已经执行（applied）。
 * 队列满返回 HAP_ERROR_WOULD_BLOCK；提交失败时 Framework 不保留 submission。
 * 接管成功后 Action 归 Input Runtime；Source 的 pause/stop/rearm 不撤销它。
 * submission 不包含 Source generation，不能用处理时 Source 的最新状态
 * 推断该 Action 的来源轮次；结果关联与消费规则由该 Source 的强类型契约定义。
 * 本接口不可从 ISR 调用，也不接受任意回调、Transport Payload 或 void message。
 */
hap_status_t hap_input_action_ingress_submit(
    hap_input_action_ingress_t *ingress,
    const hap_input_action_submission_t *submission);

#ifdef __cplusplus
}
#endif

#endif
