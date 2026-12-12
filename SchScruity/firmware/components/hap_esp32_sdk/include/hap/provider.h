/*
 * Agent Provider —— Product API 层：云端 AI Agent 交互接口
 *
 * Product 与云端 Agent Backend 交互的唯一公共接口。
 */
#ifndef HAP_PROVIDER_H
#define HAP_PROVIDER_H

#include <stdint.h>

#include <hap/audio.h>
#include <hap/error.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_AGENT_EVENT_VERSION UINT32_C(1)
#define HAP_AGENT_TEXT_VERSION UINT32_C(1)
#define HAP_AGENT_CALLBACKS_VERSION UINT32_C(3)
#define HAP_AGENT_SESSION_CONFIG_VERSION UINT32_C(1)

typedef struct hap_agent_provider hap_agent_provider_t;

/* Session ID 是 Provider 本地的 generation，0 永远不是合法值。 */
/* 使用 32 位可使 generation 校验在 ESP32-S3 目标上保持自然原子性。 */
typedef uint32_t hap_agent_session_id_t;
#define HAP_AGENT_SESSION_ID_INVALID UINT32_C(0)

typedef uint32_t hap_agent_session_mode_t;
#define HAP_AGENT_SESSION_MODE_PTT_MANUAL_STOP UINT32_C(1)
#define HAP_AGENT_SESSION_MODE_TAP_AUTO_STOP UINT32_C(2)
/* Continuous upstream; response boundaries/callbacks use provider_duplex.h. */
#define HAP_AGENT_SESSION_MODE_DUPLEX UINT32_C(3)

typedef uint32_t hap_agent_event_type_t;
#define HAP_AGENT_EVENT_RESPONSE_STARTED UINT32_C(1)
#define HAP_AGENT_EVENT_RESPONSE_EOS UINT32_C(2)
#define HAP_AGENT_EVENT_SESSION_COMPLETED UINT32_C(3)
#define HAP_AGENT_EVENT_DISCONNECTED UINT32_C(4)
#define HAP_AGENT_EVENT_ERROR UINT32_C(5)
#define HAP_AGENT_EVENT_LISTENING_STOPPED UINT32_C(6)

/*
 * LISTENING_STOPPED、RESPONSE_STARTED、RESPONSE_EOS 和 SESSION_COMPLETED
 * 属于 Session 作用域，必须携带合法 session_id。DISCONNECTED 和 ERROR 可以
 * 属于 Session 作用域；当 session_id 为 HAP_AGENT_SESSION_ID_INVALID 时，
 * 它们也可以属于连接作用域。
 *
 * LISTENING_STOPPED 在禁止接收新的上行数据后结束采集，适用于远端驱动的
 * TAP，以及 Provider 明确接管当前 PTT 输入（例如确定性文本播报）的路径。
 * RESPONSE_STARTED 发生在下行 PCM 之前；RESPONSE_EOS 是最后一个 PCM 帧之后的
 * 独立事件。SESSION_COMPLETED 正常终止 Session；Session 作用域的 DISCONNECTED
 * 和 ERROR 使用稳定的 HAP 状态终止 Session。这些 Session 终态事件同时也是
 * generation 屏障：对应回调返回后，该 Session 已排队或后续产生的回调都不能
 * 再开始执行。
 *
 * 连接作用域的 DISCONNECTED/ERROR 表示 Backend Transport 已无法继续服务当前
 * Provider，例如有限重连策略已经耗尽。它不会从 Backend 线程调用 Product
 * 代码，也不会隐式改变公共 Provider 生命周期状态。生命周期 owner 必须在自己的
 * 控制上下文中决定 stop/restart 或重新配置，不能在该回调内部处理这些操作。
 *
 * 空 PCM 非法，不能作为 EOS 哨兵。重复 EOS 或 EOS 之后到达的 PCM 会被报告一次
 * ERROR/INVALID_STATE，且不会继续转发。
 */

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_agent_event_type_t type;
  hap_status_t status;
  hap_agent_session_id_t session_id;
} hap_agent_event_t;

/*
 * UTF-8 字节区间。data 不以 NUL 结尾，并且可以包含 U+0000。Agent Text 契约
 * 不接受空消息。载荷存储只在 API 或回调明确规定的调用期间被借用。
 */
typedef struct {
  uint32_t size;
  uint32_t version;
  const uint8_t *data;
  uint32_t data_size_bytes;
} hap_agent_text_t;

/* 接收 Provider 生命周期、Session 和错误事件。 */
typedef void (*hap_agent_event_callback_fn)(
    void *user_data, const hap_agent_event_t *event);
/* 接收指定 Session 的一帧下行音频；frame 只借用到回调返回。 */
typedef void (*hap_agent_audio_callback_fn)(
    void *user_data, hap_agent_session_id_t session_id,
    const hap_audio_frame_t *frame);
/* 接收指定 Session 或连接作用域的文本；text 只借用到回调返回。 */
typedef void (*hap_agent_text_callback_fn)(
    void *user_data, hap_agent_session_id_t session_id,
    const hap_agent_text_t *text);

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_agent_event_callback_fn on_event;
  hap_agent_audio_callback_fn on_audio;
  hap_agent_text_callback_fn on_text;
  void *user_data;
  /* Optional completed input recognition for PTT/TAP. This is the user's
   * recognized utterance, separate from on_text (agent output). The nonzero
   * session_id is the original input session; interrupt/terminal/stop fences
   * apply. UTF-8 bytes are borrowed until return; copy using data_size_bytes.
   * Runs on the same bounded FIFO executor as audio; never block or render
   * here. NULL discards recognition. No partial/streaming recognition and no
   * session-state transition are implied. Available only with a backend
   * implementing recognition ingress; unsupported backends emit nothing. */
  hap_agent_text_callback_fn on_recognition_text;
} hap_agent_callbacks_t;

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_agent_session_mode_t mode;
} hap_agent_session_config_t;

/*
 * 同一个 Provider Handle 的格式保持稳定，并使用公共 S16_LE 字节表示。每个
 * Provider 实例分别声明自己的上行和下行格式；Adapter 负责厂商本地格式转换。
 * 查询任一格式前，调用方必须用 HAP_AUDIO_FORMAT_INITIALIZER（或完全等价的
 * 方式）初始化 out_format。
 */
/* 查询该 Provider 接受的上行音频格式。 */
hap_status_t hap_agent_provider_get_uplink_format(
    const hap_agent_provider_t *provider, hap_audio_format_t *out_format);
/* 查询该 Provider 产生的下行音频格式。 */
hap_status_t hap_agent_provider_get_downlink_format(
    const hap_agent_provider_t *provider, hap_audio_format_t *out_format);

/*
 * 为 Provider 配置 Product 回调。回调字段是否必选取决于该 Provider 挂载的 Port：
 * Session 操作需要 on_event，Audio 需要 on_audio，Text 需要 on_text。Provider
 * 复制回调表但借用 user_data；运行期间 user_data 必须持续有效，直到 stop 返回。
 * 只有 STOPPED 状态允许配置。回调在一个逻辑 FIFO Executor 上运行，禁止在 API
 * 或 Backend Ingress 调用栈中内联或重入执行。event、frame 和 text 载荷只借用到
 * 回调返回。回调不得对同一 Handle 调用 Provider 生命周期接口，而应通知
 * Product/Composition 控制上下文。
 */
hap_status_t hap_agent_provider_set_callbacks(
    hap_agent_provider_t *provider, const hap_agent_callbacks_t *callbacks);

/*
 * 启动 Provider。Provider 生命周期为 CREATED/STOPPED -> RUNNING -> STOPPED。
 * owner 必须串行调用 start、stop 和 destroy。stop 是回调屏障；即使 Backend
 * Transport 清理失败，也会移除待处理回调。清理失败时 Provider 保持 STOPPING，
 * 不能重新 start 或 destroy，必须由同一个 owner 重试 stop；两次重试之间不会
 * 再出现 Product 回调。对 RUNNING/STOPPING 状态的 Provider 调用 destroy 返回
 * INVALID_STATE。
 */
hap_status_t hap_agent_provider_start(hap_agent_provider_t *provider);

/*
 * 每个 Provider 实例可以选择挂载 Session、Audio 和 Text 操作。调用未挂载能力的
 * 操作返回 UNSUPPORTED。
 */

/*
 * 开始一个新的 Agent Session。命令超时可以为 0（不等待）或有限毫秒值；
 * UINT32_MAX 非法，Provider 命令不提供 FOREVER 模式。begin 失败时始终把
 * out_session_id 写为 HAP_AGENT_SESSION_ID_INVALID。owner 必须将 begin_session
 * 与生命周期调用及其他 begin 调用串行化；只有当前没有活动 Session 时才能 begin。
 * 已暴露给 Backend 的 Session ID 即使 begin 失败也不会复用，因为超时的 Backend
 * 仍可能产生迟到回调。请求的 mode 必须是选定 Backend 支持的模式。
 */
hap_status_t hap_agent_provider_begin_session(
    hap_agent_provider_t *provider,
    const hap_agent_session_config_t *config,
    hap_agent_session_id_t *out_session_id, uint32_t timeout_ms);

/*
 * 发送一帧上行音频。上行载荷只在本次调用期间被借用。HAP_OK 表示 Provider 已
 * 同步消费或深拷贝完整帧；公共契约不规定固定包时长或包大小。
 * 同一活动 TAP 轮次已结束输入时返回 CANCELLED，不转发该帧；输入结束回调
 * 可能尚在队列中。错误轮次、非运行状态及 PTT 已结束输入仍返回 INVALID_STATE。
 */
hap_status_t hap_agent_provider_send_audio(
    hap_agent_provider_t *provider, hap_agent_session_id_t session_id,
    const hap_audio_frame_t *frame, uint32_t timeout_ms);
/*
 * 结束当前 PTT 上行输入。只有远端结束命令成功后，才认为 PTT 采集已经关闭。
 */
hap_status_t hap_agent_provider_end_input(
    hap_agent_provider_t *provider, hap_agent_session_id_t session_id,
    uint32_t timeout_ms);

/*
 * 取消 TAP 采集，并先禁止接收新的上行数据。成功表示 Backend 已结束或重新准备好
 * 厂商交互轮次；随后 Framework 在回调 Executor 上发布 SESSION_COMPLETED。
 * 不支持 TAP 取消的 Backend 返回 UNSUPPORTED。
 */
hap_status_t hap_agent_provider_cancel_input(
    hap_agent_provider_t *provider, hap_agent_session_id_t session_id,
    uint32_t timeout_ms);

/*
 * 在 RESPONSE_EOS 且本地可听音频排空后，确认一次响应已经播放完成。成功表示
 * Backend 已完成厂商确认和 TAP 重新准备；随后 Framework 在回调 Executor 上发布
 * SESSION_COMPLETED。Backend 不得为同一次确认独立重复发布 SESSION_COMPLETED。
 */
hap_status_t hap_agent_provider_complete_playback(
    hap_agent_provider_t *provider, hap_agent_session_id_t session_id,
    uint32_t timeout_ms);

/*
 * 发送一条完整 UTF-8 消息。HAP_AGENT_SESSION_ID_INVALID 表示连接作用域；
 * 非零 ID 必须是当前活动 Session 的 generation。HAP_OK 表示 Backend 已同步消费
 * 或深拷贝载荷。未挂载 Text Port 的 Provider 返回 HAP_ERROR_UNSUPPORTED。
 */
hap_status_t hap_agent_provider_send_text(
    hap_agent_provider_t *provider, hap_agent_session_id_t session_id,
    const hap_agent_text_t *text, uint32_t timeout_ms);

/* Begin a response-producing UTF-8 text turn on a session-capable Text Port.
 * No active session may exist. Input is consumed/copied before return and is
 * already ended: do not send audio or call end_input. Response callbacks and
 * complete_playback/interrupt follow the normal Session contract. May return
 * UNSUPPORTED when the attached Text Port does not implement begin_text.
 * Embedded NUL is rejected. timeout_ms is bounded (not UINT32_MAX); on failure
 * out_session_id is INVALID. Must not be called from a Provider callback. */
hap_status_t hap_agent_provider_begin_text(
    hap_agent_provider_t *provider, const hap_agent_text_t *text,
    hap_agent_session_id_t *out_session_id, uint32_t timeout_ms);

/*
 * 中断当前 Session。调用远端命令前先建立本地 generation 围栏。无论远端返回
 * HAP_OK、拒绝还是超时，旧 Session 的 audio/EOS/completion 回调都会被丢弃，
 * 且不能在本地恢复。返回 HAP_OK 前，Provider 还会等待旧 Session 已经开始执行的
 * Product 回调返回。即使远端中断成功，回调屏障失败仍会作为错误返回。
 */
hap_status_t hap_agent_provider_interrupt(
    hap_agent_provider_t *provider, hap_agent_session_id_t session_id,
    uint32_t timeout_ms);

/* 停止 Provider，并形成 Product 回调屏障；失败时允许同一 owner 重试。 */
hap_status_t hap_agent_provider_stop(hap_agent_provider_t *provider);
/* 销毁已成功停止或从未启动的 Provider，并释放其 Backend。 */
hap_status_t hap_agent_provider_destroy(hap_agent_provider_t *provider);

#ifdef __cplusplus
}
#endif

#endif
