/*
 * Raw Touch —— 产品 API：连续逻辑触点事件。
 *
 * Product Behavior 只通过本头文件消费逻辑坐标。Controller 句柄、原生坐标、
 * 轮询/中断细节和手势策略都不允许穿过这个边界：Tap、Drag、Scroll、长按、
 * 命中区域等手势语义全部属于产品层，框架只投递归一化触点事件。
 */
#ifndef HAP_INPUT_TOUCH_H
#define HAP_INPUT_TOUCH_H

#include <stdint.h>

#include <hap/error.h>
#include <hap/input/types.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 各结构体的当前版本号；与 size 一起用于二进制 SDK 的 ABI 兼容校验。 */
#define HAP_TOUCH_EVENT_VERSION UINT32_C(1)
#define HAP_TOUCH_CAPABILITIES_VERSION UINT32_C(1)
#define HAP_TOUCH_STATUS_VERSION UINT32_C(1)
#define HAP_TOUCH_HANDLER_CONFIG_VERSION UINT32_C(1)

/* Opaque 句柄：Touch 运行时对象，产品不得访问其内部结构。 */
typedef struct hap_touch hap_touch_t;

/* 触点 ID：非零，从 DOWN 开始分配，同一 Generation 内的 MOVE/UP/CANCEL 沿用。 */
typedef uint32_t hap_touch_contact_id_t;
#define HAP_TOUCH_CONTACT_ID_INVALID UINT32_C(0)

/* 触点阶段：按下 -> 移动 -> 抬起，或被显式取消。 */
typedef uint32_t hap_touch_phase_t;
#define HAP_TOUCH_PHASE_DOWN UINT32_C(1)   /* 手指按下，携带新分配的 contact_id */
#define HAP_TOUCH_PHASE_MOVE UINT32_C(2)   /* 按住移动，可能被 Runtime 合并 */
#define HAP_TOUCH_PHASE_UP UINT32_C(3)     /* 抬起，携带最后一次已知坐标 */
#define HAP_TOUCH_PHASE_CANCEL UINT32_C(4) /* 触点被取消，见 cancel_reason */

/* 可选字段标志：声明事件中哪些可选数据有效。 */
typedef uint32_t hap_touch_optional_field_flags_t;
#define HAP_TOUCH_OPTIONAL_FIELD_PRESSURE (UINT32_C(1) << 0)     /* pressure 有效 */
#define HAP_TOUCH_OPTIONAL_FIELD_CONTACT_AREA (UINT32_C(1) << 1) /* 接触面积有效 */

/*
 * CANCEL 的来源。只有 CANCEL 事件使用非 NONE 值和非 HAP_OK 状态；
 * 其他阶段恒为 HAP_TOUCH_CANCEL_REASON_NONE + HAP_OK。
 */
typedef uint32_t hap_touch_cancel_reason_t;
#define HAP_TOUCH_CANCEL_REASON_NONE UINT32_C(0)            /* 非取消事件 */
#define HAP_TOUCH_CANCEL_REASON_TRACKING_LOST UINT32_C(1)   /* 硬件跟踪丢失 */
#define HAP_TOUCH_CANCEL_REASON_PROVIDER_ERROR UINT32_C(2)  /* Provider 出错 */
#define HAP_TOUCH_CANCEL_REASON_BACKPRESSURE UINT32_C(3)    /* 队列背压，无法保留终止语义 */
#define HAP_TOUCH_CANCEL_REASON_QUIESCE UINT32_C(4)         /* Quiesce 清理活跃触点 */

/* 能力标志：描述配置并坐标变换后产品可用的硬件特性。 */
typedef uint32_t hap_touch_capability_flags_t;
#define HAP_TOUCH_CAPABILITY_FLAG_PRESSURE (UINT32_C(1) << 0)     /* 支持压力 */
#define HAP_TOUCH_CAPABILITY_FLAG_CONTACT_AREA (UINT32_C(1) << 1) /* 支持接触面积 */
#define HAP_TOUCH_CAPABILITY_FLAG_POLLING (UINT32_C(1) << 2)      /* 轮询读取 */
#define HAP_TOUCH_CAPABILITY_FLAG_INTERRUPT (UINT32_C(1) << 3)    /* 中断读取 */

/* Touch 对象生命周期状态，由 Composition 通过 Bootstrap 接口驱动。 */
typedef uint32_t hap_touch_lifecycle_state_t;
#define HAP_TOUCH_LIFECYCLE_STATE_CREATED UINT32_C(1)  /* 已创建，未启动 */
#define HAP_TOUCH_LIFECYCLE_STATE_STARTED UINT32_C(2)  /* 已启动，事件入口未开放 */
#define HAP_TOUCH_LIFECYCLE_STATE_ACTIVE UINT32_C(3)   /* 激活，事件正在投递 */
#define HAP_TOUCH_LIFECYCLE_STATE_QUIESCED UINT32_C(4) /* 已静默，活跃触点已取消 */
#define HAP_TOUCH_LIFECYCLE_STATE_STOPPED UINT32_C(5)  /* 已停止，可再次启动 */
#define HAP_TOUCH_LIFECYCLE_STATE_FAULT UINT32_C(6) /* 故障态 */

/*
 * 归一化触点事件。坐标位于产品逻辑 Surface 上，恒有
 * x < surface_width 且 y < surface_height。
 *
 * event_id 在一个 Generation 内唯一；contact_id 只在同一 Generation 内稳定。
 * pressure、contact_width/contact_height 仅在 optional_fields 中对应标志位
 * 存在时有效。UP 携带最后一次已知坐标；CANCEL 携带非 NONE 的 cancel_reason
 * 和非 HAP_OK 的归一化状态。
 */
typedef struct {
  uint32_t size;
  uint32_t version;
  hap_input_event_id_t event_id; /* Framework 分配的事件 ID */
  uint64_t generation;           /* 代际号：每次 start 递增，隔离陈旧事件 */
  hap_touch_contact_id_t contact_id;
  hap_touch_phase_t phase;
  uint32_t x; /* 逻辑坐标，非硬件原生坐标 */
  uint32_t y;
  hap_touch_optional_field_flags_t optional_fields;
  uint32_t pressure;       /* 可选，上限见 capabilities.maximum_pressure */
  uint32_t contact_width;  /* 可选接触面积宽 */
  uint32_t contact_height; /* 可选接触面积高 */
  uint64_t occurred_at_us; /* 单调时钟时间戳（微秒） */
  hap_touch_cancel_reason_t cancel_reason;
  hap_status_t status;
} hap_touch_event_t;

/* 事件结构零值初始化宏，用于栈上构造或清空。 */
#define HAP_TOUCH_EVENT_INITIALIZER                                           \
  {(uint32_t)sizeof(hap_touch_event_t), HAP_TOUCH_EVENT_VERSION,              \
   HAP_INPUT_EVENT_ID_INVALID, UINT64_C(0), HAP_TOUCH_CONTACT_ID_INVALID,     \
   UINT32_C(0), UINT32_C(0), UINT32_C(0), UINT32_C(0), UINT32_C(0),          \
   UINT32_C(0), UINT32_C(0), UINT64_C(0), HAP_TOUCH_CANCEL_REASON_NONE,       \
   HAP_OK}

/*
 * Provider 配置并坐标变换之后、产品可见的能力描述。
 * position_resolution_x/y 表示逻辑坐标事件在对应轴上实际可区分的位置数，
 * 等于映射后原生位置数与逻辑 Surface 轴长度中的较小值。
 */
typedef struct {
  uint32_t size;
  uint32_t version;
  uint32_t surface_width;          /* 逻辑 Surface 宽 */
  uint32_t surface_height;         /* 逻辑 Surface 高 */
  uint32_t maximum_contact_count;  /* 支持的最大并发触点数 */
  uint32_t position_resolution_x;  /* X 轴分辨率 */
  uint32_t position_resolution_y;  /* Y 轴分辨率 */
  uint32_t maximum_pressure;       /* 压力上限，用于归一化 */
  hap_touch_capability_flags_t flags;
} hap_touch_capabilities_t;

#define HAP_TOUCH_CAPABILITIES_INITIALIZER                                    \
  {(uint32_t)sizeof(hap_touch_capabilities_t),                                \
   HAP_TOUCH_CAPABILITIES_VERSION, UINT32_C(0), UINT32_C(0), UINT32_C(0),    \
   UINT32_C(0), UINT32_C(0), UINT32_C(0), UINT32_C(0)}

/*
 * 运行状态快照。计数器为粘性计数：create 时清零，跨 stop/start 周期累计。
 * coalesced_move_count：被 latest-wins 合并掉的 MOVE 数；
 * dropped_move_count：被丢弃的 MOVE 数；
 * cancelled_contact_count：被取消的触点数。
 */
typedef struct {
  uint32_t size;
  uint32_t version;
  hap_touch_lifecycle_state_t lifecycle_state;
  uint64_t generation; /* 当前代际号 */
  uint32_t active_contact_count;
  uint64_t accepted_event_count;
  uint64_t coalesced_move_count;
  uint64_t dropped_move_count;
  uint64_t cancelled_contact_count;
  hap_status_t last_error;
} hap_touch_status_t;

#define HAP_TOUCH_STATUS_INITIALIZER                                          \
  {(uint32_t)sizeof(hap_touch_status_t), HAP_TOUCH_STATUS_VERSION,            \
   HAP_TOUCH_LIFECYCLE_STATE_CREATED, UINT64_C(0), UINT32_C(0), UINT64_C(0), \
   UINT64_C(0), UINT64_C(0), UINT64_C(0), HAP_OK}

/*
 * 产品触点回调。event 是借用指针，仅在回调执行期间有效；回调必须把
 * 固定大小的事件复制出去后立即返回，不得无限期等待。
 * 回调在 Touch 自有的执行上下文上串行、按 FIFO 顺序执行；
 * 回调内禁止调用 Touch 的任何生命周期函数。
 */
typedef void (*hap_touch_handler_fn)(void *user_data,
                                     const hap_touch_event_t *event);

/* Handler 配置。config 整体被拷贝，user_data 保持借用直到 clear 或 destroy。 */
typedef struct {
  uint32_t size;
  uint32_t version;
  hap_touch_handler_fn handler;
  void *user_data;
} hap_touch_handler_config_t;

#define HAP_TOUCH_HANDLER_CONFIG_INITIALIZER(handler_, user_data_)            \
  {(uint32_t)sizeof(hap_touch_handler_config_t),                              \
   HAP_TOUCH_HANDLER_CONFIG_VERSION, (handler_), (user_data_)}

/*
 * 能力与状态查询。输出参数必须先由对应 INITIALIZER 初始化；实现会校验
 * size/version 精确匹配，先清空输出字节、恢复 size/version 后再填充结果。
 */
hap_status_t hap_touch_get_capabilities(
    const hap_touch_t *touch, hap_touch_capabilities_t *out_capabilities);
hap_status_t hap_touch_get_status(const hap_touch_t *touch,
                                  hap_touch_status_t *out_status);

/*
 * 一个 Touch 对象有且只有一个产品 Handler。
 * set/clear 只允许在 CREATED 或 STOPPED 状态调用；重复 set 返回
 * HAP_ERROR_ALREADY_EXISTS；clear 未设置的 handler 是幂等成功。
 * handler 配置被拷贝，user_data 保持借用直到 clear 或 destroy。
 */
hap_status_t hap_touch_set_handler(
    hap_touch_t *touch, const hap_touch_handler_config_t *config);
hap_status_t hap_touch_clear_handler(hap_touch_t *touch);

#ifdef __cplusplus
}
#endif

#endif
