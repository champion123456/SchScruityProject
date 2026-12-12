/*
 * Agent Provider SPI —— Extension 层：云端 Agent Backend 创建与接入
 *
 * 面向实现 Agent Backend 的平台/第三方开发者，不面向 Product。
 * 定义 Backend Ops、Provider Config 和 create / ingress 函数。
 */
#ifndef HAP_EXTENSION_PROVIDER_AGENT_PROVIDER_H
#define HAP_EXTENSION_PROVIDER_AGENT_PROVIDER_H

#include <stdint.h>

#include <hap/provider.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_AGENT_BACKEND_OPS_VERSION UINT32_C(2)
#define HAP_AGENT_PROVIDER_CONFIG_VERSION UINT32_C(2)

#define HAP_AGENT_PROVIDER_DEFAULT_CALLBACK_QUEUE_CAPACITY UINT32_C(8)
#define HAP_AGENT_PROVIDER_DEFAULT_AUDIO_FRAME_CAPACITY_BYTES UINT32_C(16384)
#define HAP_AGENT_PROVIDER_DEFAULT_TEXT_CAPACITY_BYTES UINT32_C(4096)

/*
 * Core Backend SPI
 * ----------------
 * Backend 只拥有远端 Agent 连接和协议。Framework 拥有公共 Provider Handle、
 * 生命周期状态、HAP Session generation、回调顺序、回调执行和本地 generation
 * 围栏。
 *
 * Framework 先准备回调 Executor，成功后才调用 start() 准备 Backend 和 Transport。
 * Executor 准备失败时不调用 Backend start/quiesce/stop；Provider 可重试或销毁。
 * activate() 才允许 Backend Ingress。Framework 排空并停止 Executor 前，
 * quiesce() 必须阻止新的 Ingress。Framework 会先关闭自己的 Ingress Gate，因此
 * quiesce 错误不会削弱本地回调屏障，清理仍会继续。stop() 释放运行中的 Transport
 * 资源；失败后 Framework 可以再次调用，而无需重新执行 quiesce/activate。
 * destroy() 释放 Backend Context，在 Provider 成功创建后只调用一次。
 *
 * Core 生命周期操作是必选的。begin_session 和 interrupt 是一组可选操作；
 * Provider 没有 Session 能力时两者都应为 NULL。cancel_input 和
 * complete_playback 是相互独立的可选 TAP/响应操作。每个操作只有在厂商命令和
 * 所需 Transport 重新准备完成后才返回。返回 HAP_OK 后由 Framework 发布
 * SESSION_COMPLETED，因此 Backend 不得为该操作重复发布终态事件。
 *
 * Framework 拥有 FIFO Executor，以及已经通过 Ingress 接受的 Product 回调屏障。
 * Backend 仍负责厂商回调串行化、厂商载荷/Context 生命周期和安全重新准备语义。
 * 如果厂商回调没有稳定的逐 Session 标识，interrupt() 和下一次 begin_session()
 * 必须阻止迟到的旧回调绑定到新的 HAP Session。Backend 永远不能直接调用
 * Product 回调。
 */
/* 准备 Backend，并把公共 Provider Handle 提供给 Backend。 */
typedef hap_status_t (*hap_agent_backend_start_fn)(
    void *context, hap_agent_provider_t *provider);
/* Backend 的通用生命周期操作，用于 activate、quiesce、stop 和 destroy。 */
typedef hap_status_t (*hap_agent_backend_lifecycle_fn)(void *context);
/* 使用 Framework 分配的 Session ID 启动一次 Backend Session。 */
typedef hap_status_t (*hap_agent_backend_begin_session_fn)(
    void *context, hap_agent_session_id_t session_id,
    const hap_agent_session_config_t *config, uint32_t timeout_ms);
/* 对指定 Session 执行取消输入、完成播放或中断操作。 */
typedef hap_status_t (*hap_agent_backend_interrupt_fn)(
    void *context, hap_agent_session_id_t session_id, uint32_t timeout_ms);

typedef struct {
  uint32_t size;
  uint32_t version;
  /* 准备 Backend，并建立与公共 Provider 的关联。 */
  hap_agent_backend_start_fn start;
  /* 打开 Backend Ingress。 */
  hap_agent_backend_lifecycle_fn activate;
  /* 关闭新的 Backend Ingress，并形成厂商回调静默点。 */
  hap_agent_backend_lifecycle_fn quiesce;
  /* 释放运行中的 Transport 资源。 */
  hap_agent_backend_lifecycle_fn stop;
  /* 可选：开始一个 Session。 */
  hap_agent_backend_begin_session_fn begin_session;
  /* 可选：取消 TAP 输入。 */
  hap_agent_backend_interrupt_fn cancel_input;
  /* 可选：完成播放确认和重新准备。 */
  hap_agent_backend_interrupt_fn complete_playback;
  /* 可选：中断当前 Session。 */
  hap_agent_backend_interrupt_fn interrupt;
  /* 释放 Backend Context。 */
  hap_agent_backend_lifecycle_fn destroy;
} hap_agent_backend_ops_t;

typedef struct {
  uint32_t size;
  uint32_t version;
  /* 必选：Backend 操作表。 */
  const hap_agent_backend_ops_t *backend_ops;
  /* 必选：Backend 上下文，创建成功后由 Framework 持有至 destroy() 完成。 */
  void *backend_context;
  /* 必选：回调队列容量，始终不得为 0。 */
  uint32_t callback_queue_capacity;
  /* Ingress 深拷贝上限；未挂载 Audio Port 时可为 0。 */
  uint32_t callback_audio_frame_capacity_bytes;
  /* 回调任务栈大小；0 表示使用 Platform 验证默认，必须承载得起 Provider
   * 回调调用链，不得回退到仅够创建任务的最小栈。 */
  uint32_t callback_task_stack_size_bytes;
  /* Text/recognition Ingress 深拷贝上限；两类均不使用时可为 0。 */
  uint32_t callback_text_capacity_bytes;
} hap_agent_provider_config_t;

#define HAP_AGENT_PROVIDER_CONFIG_INITIALIZER(backend_ops_,                 \
                                              backend_context_)             \
  {                                                                         \
    sizeof(hap_agent_provider_config_t), HAP_AGENT_PROVIDER_CONFIG_VERSION, \
        (backend_ops_), (backend_context_),                                 \
        HAP_AGENT_PROVIDER_DEFAULT_CALLBACK_QUEUE_CAPACITY,                 \
        HAP_AGENT_PROVIDER_DEFAULT_AUDIO_FRAME_CAPACITY_BYTES, UINT32_C(0), \
        HAP_AGENT_PROVIDER_DEFAULT_TEXT_CAPACITY_BYTES                      \
  }

/*
 * 创建公共 AgentProvider，并把 Backend 接入 Framework 生命周期与回调 Executor。
 * 成功后 Framework 拥有 backend_context，直到 backend_ops.destroy() 完成；
 * 失败时所有权仍归调用方。Backend Factory 可以保留指向具体 Context 的非拥有指针，
 * 用于私有强类型扩展，例如 send_text；但不得释放该 Context，并且使用它时必须
 * 遵守公共 Provider 生命周期。
 */
hap_status_t hap_agent_provider_create(
    const hap_agent_provider_config_t *config,
    hap_agent_provider_t **out_provider);

/*
 * 提交规范化的 Backend Event。返回前会复制 event；Backend/厂商线程永远不能
 * 直接调用 Product 回调。
 *
 * Session Event 必须携带合法 session_id。没有 Session Port 的 Backend 可以使用
 * HAP_AGENT_SESSION_ID_INVALID 报告连接作用域的 DISCONNECTED 或 ERROR；
 * Framework 仍通过同一个 Product on_event 回调和 Provider 回调屏障投递。
 */
hap_status_t hap_agent_provider_ingress_event(
    hap_agent_provider_t *provider, const hap_agent_event_t *event);

/* Submit a completed PTT/TAP input transcription, with its original nonzero
 * session ID. Does not require an Agent Text Port or change session state.
 * UTF-8 is validated and deep-copied before return, bounded by
 * callback_text_capacity_bytes. Oversize returns BUFFER_TOO_SMALL without
 * truncation, a full FIFO returns WOULD_BLOCK without terminating the turn.
 * Missing consumer, retired session or stopped provider is an HAP_OK discard.
 * Backend must isolate vendor callbacks lacking per-turn identity before
 * ingress. Partial results and DUPLEX are not supported by this contract. */
hap_status_t hap_agent_provider_ingress_recognition_text(
    hap_agent_provider_t *provider, hap_agent_session_id_t session_id,
    const hap_agent_text_t *text);

#ifdef __cplusplus
}
#endif

#endif
