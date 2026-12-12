/*
 * Raw Touch Provider SPI —— 平台无关的触点 Provider 契约。
 * 第三方扩展或平台实现通过本头文件接入 Touch Runtime：
 * Provider 负责硬件读取、Contact Tracking，并在事件进入 Runtime 前
 * 完成原生坐标到产品逻辑坐标的变换。
 */
#ifndef HAP_EXTENSION_INPUT_TOUCH_PROVIDER_H
#define HAP_EXTENSION_INPUT_TOUCH_PROVIDER_H

#include <stdint.h>

#include <hap/error.h>
#include <hap/input/touch.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_TOUCH_PROVIDER_CAPABILITIES_VERSION UINT32_C(1)
#define HAP_TOUCH_PROVIDER_SURFACE_CONFIG_VERSION UINT32_C(1)
#define HAP_TOUCH_PROVIDER_EVENT_VERSION UINT32_C(1)
#define HAP_TOUCH_PROVIDER_EVENT_SINK_VERSION UINT32_C(1)
#define HAP_TOUCH_PROVIDER_STATE_VERSION UINT32_C(1)
#define HAP_TOUCH_PROVIDER_OPS_VERSION UINT32_C(1)
#define HAP_TOUCH_PROVIDER_CONFIG_VERSION UINT32_C(1)
#define HAP_TOUCH_PROVIDER_ID_MAX_BYTES UINT32_C(95)

/* Opaque 句柄：触点 Provider 对象。 */
typedef struct hap_touch_provider hap_touch_provider_t;

/* Provider 自身能力，create 之后、configure 之前由 Framework 查询。 */
typedef struct {
  uint32_t size;
  uint32_t version;
  uint32_t maximum_contact_count; /* 硬件支持的最大并发触点数 */
  uint32_t position_resolution_x; /* 输出逻辑 X 轴实际可区分位置数 */
  uint32_t position_resolution_y; /* 输出逻辑 Y 轴实际可区分位置数 */
  uint32_t maximum_pressure;      /* 压力上限 */
  hap_touch_capability_flags_t flags;
} hap_touch_provider_capabilities_t;

#define HAP_TOUCH_PROVIDER_CAPABILITIES_INITIALIZER                           \
  {(uint32_t)sizeof(hap_touch_provider_capabilities_t),                       \
   HAP_TOUCH_PROVIDER_CAPABILITIES_VERSION, UINT32_C(0), UINT32_C(0),        \
   UINT32_C(0), UINT32_C(0), UINT32_C(0)}

/*
 * Framework 下发给 Provider 的产品逻辑 Surface 配置。
 * Provider 输出的坐标必须已经使用这个逻辑 Surface；
 * Controller 原生坐标永远不进入通用 Touch Runtime。
 */
typedef struct {
  uint32_t size;
  uint32_t version;
  uint32_t surface_width;
  uint32_t surface_height;
  uint32_t requested_contact_count; /* 产品请求的最大触点数，不超过硬件上限 */
} hap_touch_provider_surface_config_t;

#define HAP_TOUCH_PROVIDER_SURFACE_CONFIG_INITIALIZER(width_, height_, count_) \
  {(uint32_t)sizeof(hap_touch_provider_surface_config_t),                     \
   HAP_TOUCH_PROVIDER_SURFACE_CONFIG_VERSION, (width_), (height_), (count_)}

/*
 * Provider 提交的事件。不包含 Framework 的 event_id 和 generation：
 * Generation 由 Event Sink 参数携带（Generation 栅栏），event_id 在
 * Runtime 接受事件之后才分配。submit 返回 HAP_OK 前所有值均已被拷贝。
 */
typedef struct {
  uint32_t size;
  uint32_t version;
  hap_touch_contact_id_t contact_id;
  hap_touch_phase_t phase;
  uint32_t x; /* 已变换到产品逻辑 Surface 的坐标 */
  uint32_t y;
  hap_touch_optional_field_flags_t optional_fields;
  uint32_t pressure;
  uint32_t contact_width;
  uint32_t contact_height;
  uint64_t occurred_at_us; /* 单调时钟时间戳（微秒） */
  hap_touch_cancel_reason_t cancel_reason;
  hap_status_t status;
} hap_touch_provider_event_t;

#define HAP_TOUCH_PROVIDER_EVENT_INITIALIZER                                  \
  {(uint32_t)sizeof(hap_touch_provider_event_t),                              \
   HAP_TOUCH_PROVIDER_EVENT_VERSION, HAP_TOUCH_CONTACT_ID_INVALID,            \
   UINT32_C(0), UINT32_C(0), UINT32_C(0), UINT32_C(0), UINT32_C(0),          \
   UINT32_C(0), UINT32_C(0), UINT64_C(0), HAP_TOUCH_CANCEL_REASON_NONE,       \
   HAP_OK}

/* Event Sink 提交函数：由 Framework 实现，Provider 通过它投递事件。 */
typedef hap_status_t (*hap_touch_provider_event_sink_fn)(
    void *sink_context, uint64_t generation,
    const hap_touch_provider_event_t *event);

/*
 * Event Sink 描述。Provider 在 attach_event_sink 时拷贝本结构。
 * 只允许从普通任务调用 submit，禁止在中断上下文调用。
 * 返回 HAP_OK 表示 Runtime 已接受或安全合并该事件；
 * 返回 WOULD_BLOCK 表示 Runtime 未保留任何内容。
 */
typedef struct {
  uint32_t size;
  uint32_t version;
  hap_touch_provider_event_sink_fn submit;
  void *sink_context;
  uint64_t generation; /* 本轮 start 的代际号，用于陈旧事件栅栏 */
} hap_touch_provider_event_sink_t;

#define HAP_TOUCH_PROVIDER_EVENT_SINK_INITIALIZER(submit_, context_,          \
                                                  generation_)                \
  {(uint32_t)sizeof(hap_touch_provider_event_sink_t),                         \
   HAP_TOUCH_PROVIDER_EVENT_SINK_VERSION, (submit_), (context_),              \
   (generation_)}

/* Provider 生命周期状态，比 Touch 多一个 CONFIGURED 阶段。 */
typedef uint32_t hap_touch_provider_lifecycle_state_t;
#define HAP_TOUCH_PROVIDER_LIFECYCLE_STATE_CREATED UINT32_C(1)    /* 已创建 */
#define HAP_TOUCH_PROVIDER_LIFECYCLE_STATE_CONFIGURED UINT32_C(2) /* 已配置 Surface */
#define HAP_TOUCH_PROVIDER_LIFECYCLE_STATE_STARTED UINT32_C(3)    /* 已启动 */
#define HAP_TOUCH_PROVIDER_LIFECYCLE_STATE_ACTIVE UINT32_C(4)     /* 激活，事件流入 */
#define HAP_TOUCH_PROVIDER_LIFECYCLE_STATE_QUIESCED UINT32_C(5)   /* 已静默 */
#define HAP_TOUCH_PROVIDER_LIFECYCLE_STATE_STOPPED UINT32_C(6)    /* 已停止 */
#define HAP_TOUCH_PROVIDER_LIFECYCLE_STATE_FAULT UINT32_C(7)      /* 故障态 */

/* Provider 状态快照。 */
typedef struct {
  uint32_t size;
  uint32_t version;
  hap_touch_provider_lifecycle_state_t lifecycle_state;
  uint32_t active_contact_count; /* 当前活跃触点数 */
  hap_status_t last_error;
} hap_touch_provider_state_t;

#define HAP_TOUCH_PROVIDER_STATE_INITIALIZER                                  \
  {(uint32_t)sizeof(hap_touch_provider_state_t),                              \
   HAP_TOUCH_PROVIDER_STATE_VERSION,                                          \
   HAP_TOUCH_PROVIDER_LIFECYCLE_STATE_CREATED, UINT32_C(0), HAP_OK}

/*
 * Provider 必须实现的函数表。所有调用由 Touch 生命周期 Owner 串行化。
 *
 * - query_capabilities / configure：不得启动硬件，不得产生事件；
 * - attach_event_sink：每次 start 前调用一次，携带新的 generation；
 * - start：准备资源；activate：打开事件源；
 * - quiesce：关闭新输入，并形成 Provider 侧的回调屏障；
 * - stop：释放本轮 start 申请的资源；
 * - destroy：释放 Provider 上下文。
 */
typedef struct {
  uint32_t size;
  uint32_t version;
  hap_status_t (*query_capabilities)(
      void *provider_context,
      hap_touch_provider_capabilities_t *out_capabilities);
  hap_status_t (*configure)(
      void *provider_context,
      const hap_touch_provider_surface_config_t *surface_config);
  hap_status_t (*attach_event_sink)(
      void *provider_context,
      const hap_touch_provider_event_sink_t *event_sink);
  hap_status_t (*start)(void *provider_context);
  hap_status_t (*activate)(void *provider_context);
  hap_status_t (*quiesce)(void *provider_context);
  hap_status_t (*stop)(void *provider_context);
  hap_status_t (*get_state)(void *provider_context,
                            hap_touch_provider_state_t *out_state);
  hap_status_t (*destroy)(void *provider_context);
} hap_touch_provider_ops_t;

#define HAP_TOUCH_PROVIDER_OPS_INITIALIZER(                                   \
    capabilities_, configure_, attach_sink_, start_, activate_, quiesce_,    \
    stop_, state_, destroy_)                                                  \
  {(uint32_t)sizeof(hap_touch_provider_ops_t), HAP_TOUCH_PROVIDER_OPS_VERSION, \
   (capabilities_), (configure_), (attach_sink_), (start_), (activate_),      \
   (quiesce_), (stop_), (state_), (destroy_)}

/* Provider 创建配置：ID、函数表和实现私有上下文。 */
typedef struct {
  uint32_t size;
  uint32_t version;
  const char *provider_id;         /* create 时拷贝 */
  hap_touch_provider_ops_t ops;    /* create 时拷贝 */
  void *provider_context;          /* 实现私有上下文，所有权见下方说明 */
} hap_touch_provider_config_t;

#define HAP_TOUCH_PROVIDER_CONFIG_INITIALIZER(provider_id_, ops_, context_)   \
  {(uint32_t)sizeof(hap_touch_provider_config_t),                             \
   HAP_TOUCH_PROVIDER_CONFIG_VERSION, (provider_id_), (ops_), (context_)}

/*
 * 创建 Provider。create 拷贝 provider_id 和 ops。
 * 成功后 Provider 拥有 provider_context，由 destroy 释放；
 * 失败时 provider_context 仍归工厂（调用方）所有。
 */
hap_status_t hap_touch_provider_create(
    const hap_touch_provider_config_t *config,
    hap_touch_provider_t **out_provider);
hap_status_t hap_touch_provider_query_capabilities(
    hap_touch_provider_t *provider,
    hap_touch_provider_capabilities_t *out_capabilities);
hap_status_t hap_touch_provider_configure(
    hap_touch_provider_t *provider,
    const hap_touch_provider_surface_config_t *surface_config);
hap_status_t hap_touch_provider_attach_event_sink(
    hap_touch_provider_t *provider,
    const hap_touch_provider_event_sink_t *event_sink);
hap_status_t hap_touch_provider_start(hap_touch_provider_t *provider);
hap_status_t hap_touch_provider_activate(hap_touch_provider_t *provider);
hap_status_t hap_touch_provider_quiesce(hap_touch_provider_t *provider);
hap_status_t hap_touch_provider_stop(hap_touch_provider_t *provider);
hap_status_t hap_touch_provider_get_state(
    hap_touch_provider_t *provider, hap_touch_provider_state_t *out_state);
hap_status_t hap_touch_provider_destroy(hap_touch_provider_t *provider);

#ifdef __cplusplus
}
#endif

#endif
