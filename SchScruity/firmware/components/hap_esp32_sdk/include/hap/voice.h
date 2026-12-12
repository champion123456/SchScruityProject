/*
 * Voice Session —— Product API 层：语音交互会话
 *
 * Product 驱动语音交互的唯一接口，封装 PTT/TAP/DUPLEX 产品契约。
 */
#ifndef HAP_VOICE_H
#define HAP_VOICE_H

#include <stdint.h>

#include <hap/audio.h>
#include <hap/audio/playback.h>
#include <hap/error.h>
#include <hap/provider.h>
#include <hap/provider_duplex.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_VOICE_SESSION_MIN_UPLINK_BUFFER_BYTES UINT32_C(2)
#define HAP_VOICE_SESSION_MAX_UPLINK_BUFFER_BYTES UINT32_C(8192)
#define HAP_VOICE_SESSION_MAX_CALLBACK_TIMEOUT_MS UINT32_C(5000)

typedef struct hap_voice_session hap_voice_session_t;
typedef uint32_t hap_voice_session_state_t;

#define HAP_VOICE_SESSION_STATE_CREATED UINT32_C(1)
#define HAP_VOICE_SESSION_STATE_IDLE UINT32_C(2)
#define HAP_VOICE_SESSION_STATE_CAPTURING UINT32_C(3)
#define HAP_VOICE_SESSION_STATE_WAITING_RESPONSE UINT32_C(4)
#define HAP_VOICE_SESSION_STATE_PLAYING UINT32_C(5)
#define HAP_VOICE_SESSION_STATE_ERROR UINT32_C(6)
#define HAP_VOICE_SESSION_STATE_STOPPED UINT32_C(7)

#define HAP_VOICE_SESSION_SNAPSHOT_VERSION UINT32_C(1)
/*
 * In DUPLEX, capture_active remains true in CAPTURING, WAITING_RESPONSE and
 * PLAYING. input_active reports remote speech detection, not microphone power.
 * response_eos means no more reply data; audible drain/ack may still be pending.
 */
typedef struct {
  uint32_t size;
  uint32_t version;
  hap_voice_session_state_t state;
  uint32_t capture_active;
  uint32_t input_active;
  hap_agent_response_id_t response_id;
  uint32_t response_eos;
} hap_voice_session_snapshot_t;

#define HAP_VOICE_SESSION_SNAPSHOT_INITIALIZER \
  {sizeof(hap_voice_session_snapshot_t), HAP_VOICE_SESSION_SNAPSHOT_VERSION, \
   0U, 0U, 0U, HAP_AGENT_RESPONSE_ID_INVALID, 0U}

/* Thread-safe coherent snapshot; initialize size/version before calling. */
hap_status_t hap_voice_session_get_snapshot(
    const hap_voice_session_t *session, hap_voice_session_snapshot_t *snapshot);

/*
 * VoiceSession 实现在构造时选定的 PTT、TAP 或 DUPLEX 契约。
 * DUPLEX 的 begin_turn 只在开始持续会话时调用一次；云端检测驱动后续输入轮次，
 * 播放与回复完成均不停止采集。interrupt 结束整个持续会话并回到 IDLE。
 * Composition 通过 hap_bootstrap/voice/session.h 创建和销毁该对象。
 *
 * 生命周期调用由 owner task 串行执行。Provider 回调可以并发更新可观察状态；
 * get_state/get_last_status 是线程安全的。带超时参数的调用拒绝 UINT32_MAX，
 * 并且不会无限期等待。
 */
/* 启动 VoiceSession，并按构造配置准备 Provider、Audio 和可选 KWS 依赖。 */
hap_status_t hap_voice_session_start(hap_voice_session_t *session);
/*
 * 在 CREATED/STOPPED 配置可选的收音开始/结束提示音；NULL 单独关闭该项，
 * 两项可引用同一个 Source。仅支持无 KWS 的 TAP/PTT。Source 必须是可重启的
 * 有限受控 PCM Source，格式与 Sink 相同；采集 Source/Sink 也须支持受控生命
 * 周期，Sink 须支持真实 drain。格式或能力不满足返回 UNSUPPORTED，活动期
 * 返回 INVALID_STATE，失败保留原配置。成功后独占借用 Source 到替换、清空或
 * Session 销毁；stop 成功仍保留配置，不可把它同时交给 Playback/play_local。
 * 同一素材需要用于其他播放时应创建独立 Source 句柄，可共享只读 PCM 字节。
 *
 * begin_turn/begin_ptt 先停稳 TAP 遗留采集，在 Provider begin 成功后播放开始音，
 * 真实排空后启动采集；Provider begin 失败不播音。开始音表示即将开始采集，
 * 不承诺扬声器结束到第一帧有效采样之间声学零延迟。
 * PTT 停止采集后播放结束音，排空后才 end_input；TAP 在 LISTENING_STOPPED
 * 的 Provider FIFO 回调内停止采集并同步排空结束音，后续回复回调按序继续。
 * Provider 连接保持，产品不得自行在轮次边界重复播放这些提示音。
 *
 * 提示音应不超过 1 秒。每次播放总预算 3000ms，另有最多 3000ms/三次清理
 * 尝试；这些预算独立于 begin/end 的 Provider 命令 timeout_ms。有限等待期间
 * 使用独立 512 字节 PCM 缓冲，不占用上行缓冲，也不创建播放任务。播放失败
 * 使本轮 ERROR；清理失败保留借用，owner 必须 stop 重试成功后再释放依赖。
 * interrupt/stop 取消 TAP 回调中的提示音，并跨过 Provider 回调屏障后清理；
 * 屏障失败不与尚在运行的提示音并发操作 Sink。所有生命周期仍由同一 owner
 * 串行调用；配置、开始音和 PTT 结束音不能与其他生命周期调用并发。
 */
hap_status_t hap_voice_session_set_turn_cues(hap_voice_session_t *session,
    hap_audio_source_t *capture_start, hap_audio_source_t *capture_end);
/* 开始 PTT/TAP 一轮交互，或开始一个持续 DUPLEX 会话。 */
hap_status_t hap_voice_session_begin_turn(
    hap_voice_session_t *session, uint32_t timeout_ms);
/* 兼容入口：仅适用于配置为 PTT 模式的会话。 */
hap_status_t hap_voice_session_begin_ptt(
    hap_voice_session_t *session, uint32_t timeout_ms);
/*
 * 由 owner task 驱动在构造时选定的处理路径：IDLE 状态下向 KWS 喂入音频，
 * CAPTURING 状态下推进 Provider 上行。DUPLEX 在 WAITING_RESPONSE/PLAYING 中
 * 同样推进上行；ERROR 时先在 owner 上下文停止 Source。其他状态返回 WOULD_BLOCK。
 * 通过 create_with_wake_interrupt 构造时，等待/播放期间也推进本地 KWS；
 * PTT/TAP 的该阶段不上传音频。该构造的 ERROR 同样由 owner 停止 Source。
 * 有本地播放请求时，优先推进该请求，复用上行缓冲且不采集/上传音频。
 * 本地 PCM 的每次 prepare/pull/push/finish/drain 分别使用 timeout_ms，并受
 * 请求剩余预算约束。pump 在 timeout_ms 内启动若干步骤，最后一步仍有完整
 * I/O 预算，故它不是整个调用的统一截止时间。push/finish 不重试部分写入，
 * 建议本地播放用 200ms。
 * 麦克风暂停最多等待 min(请求剩余预算, 3000ms)；请求清理和麦克风恢复另用
 * 合计 3000ms、最多三次清理尝试，不受本次 PCM 预算约束。清理耗尽后保留
 * QUIESCING 并把会话置 ERROR，owner 须调用 stop 重试，不能销毁借用的 Source。
 */
hap_status_t hap_voice_session_pump(
    hap_voice_session_t *session, uint32_t timeout_ms);
/*
 * 在保持 Provider 连接时非阻塞接纳一个停止的、有限的本地 PCM Source；不在
 * 接纳中启动 I/O，不排队/替换/混音。仅支持未配置 KWS 的 PTT/TAP，会话必须
 * IDLE、无活动 Provider generation、无在途音频/事件回调、begin/Source 转换/回复完成操作；忙时
 * 返回 WOULD_BLOCK，CREATED/STOPPED/ERROR 返回 INVALID_STATE。KWS/DUPLEX
 * 或缺少受控 Audio 生命周期/真实 drain 时返回 UNSUPPORTED，均无副作用。
 * 本地 Source 格式须与 Sink 完全相同，并满足有限 Audio Source 的 EOS 契约。
 * timeout_ms 为接纳到排空的总预算，范围 1..UINT32_MAX-1。成功借用 Source，
 * 返回非零且会话存活期内不复用的 request_id；失败时 out_request_id=0。
 *
 * owner 必须持续 pump；Framework 停稳原来活跃的麦克风后才播放，排空并停止
 * 本地 Source 后恢复原麦克风状态，不启动原本未运行的麦克风。该请求期间
 * begin_turn/begin_ptt/interrupt 返回 WOULD_BLOCK；结束请求使用 cancel_local。
 * 若需抢占语音，先 interrupt 原轮并确认会话 IDLE，再接纳本地请求。
 * 云会话状态不会为本地声音变成 PLAYING；用下方独立状态查询判断本地进度。
 * DRAINED 要求真实排空、Source 清理和麦克风恢复均完成。正常取消为 INTERRUPTED；
 * Source/I/O/超时失败在清理成功后为 FAILED，通常不影响云会话。麦克风生命周期
 * 失败或清理耗尽使会话 ERROR；Provider ERROR/DISCONNECTED 取消本地请求，保留
 * 原会话错误且不恢复麦克风。QUIESCING 保留借用，终态或 session stop 成功后
 * 才能销毁/重用 Source。stop 不恢复麦克风，成功后清除本地 ID/error，ID计数不重置。
 *
 * play_local 和 pump/start/begin/end/interrupt/stop/destroy 由同一 owner 串行调用；
 * cancel_local/get_local_playback_status 可跨普通任务调用，但不得与 destroy 并发。
 */
hap_status_t hap_voice_session_play_local(hap_voice_session_t *session,
    hap_audio_source_t *source, uint32_t timeout_ms, uint64_t *out_request_id);
/* 初始化 out_status 的 size/version；终态保留到下次接纳或 stop 成功。
 * submitted_frames 只计成功提交，不代表 DAC 已播放；不会回调 Product。 */
hap_status_t hap_voice_session_get_local_playback_status(
    hap_voice_session_t *session, hap_audio_playback_status_t *out_status);
/* 非阻塞取消；旧 ID 返回 NOT_FOUND，同一终态 ID 幂等成功。取消与真实 drain
 * 确认互斥，drain 先确认时后续取消不改写该结果；仍须完成清理和麦克风恢复。 */
hap_status_t hap_voice_session_cancel_local(
    hap_voice_session_t *session, uint64_t request_id);

/*
 * 每次最多拉取并转发一个非空 Source 帧。timeout_ms 分别作为本次 Source pull 和
 * Provider send 的有限等待预算，不是整个调用的统一截止时间。构造时配置的上行
 * buffer 所代表的采集时长必须能在该 Source pull 预算内完成，否则正常 Source 也会
 * 持续返回 TIMEOUT。Provider 发送失败时保留该帧为 pending；下次调用会先使用完全
 * 相同的字节、格式、时间戳和 generation 重试，再拉取新的 Source 帧。只要仍有这种
 * pending 帧，end_ptt 就返回 WOULD_BLOCK。
 * DUPLEX 的 pending 帧属于持续 session，不随回复切换重新发送或丢弃。
 * TAP Provider 关闭输入而 LISTENING_STOPPED 回调尚未交付时，丢弃该轮未发送
 * 帧并返回 WOULD_BLOCK，等待回调推进状态，不把正常断句当作会话故障。
 */
hap_status_t hap_voice_session_pump_uplink(
    hap_voice_session_t *session, uint32_t timeout_ms);
/* 结束当前 PTT 上行输入，并在仍有 pending 音频帧时返回 WOULD_BLOCK。
 * 启用本地唤醒打断时保留采集供 KWS 使用，不再将这些帧上传。 */
hap_status_t hap_voice_session_end_ptt(
    hap_voice_session_t *session, uint32_t timeout_ms);
/*
 * RESPONSE_EOS 回调完成且本地可听音频排空后，由 owner task 调用此接口进行确认。
 * 此时 Session 已从 PLAYING 回到 WAITING_RESPONSE；在 PLAYING 中调用返回
 * INVALID_STATE。Provider player pump 本轮返回 0 字节只表示暂时没有可取数据，不能
 * 用来推断 EOS。没有待处理的播放 ACK 时返回 WOULD_BLOCK；若 Product 在本地音频
 * 排空前调用而收到 WOULD_BLOCK，必须在后续 owner task 迭代中继续重试，直到返回
 * OK 或 Session 状态改变，不能只在 PLAYING→WAITING 的边沿调用一次。
 * 上述 PLAYING 状态限制适用于 PTT/TAP。DUPLEX 中由 owner 每轮调用：
 * 本函数以不等待方式推进 Sink 输出完成查询和带回复编号
 * 的确认，WOULD_BLOCK 时必须继续 pump 上行并在后续迭代重试；不会在回调里等待
 * 整段播放完成。云端打断会取消旧回复确认，持续会话仍可接受新的输入。
 */
hap_status_t hap_voice_session_complete_playback(
    hap_voice_session_t *session, uint32_t timeout_ms);
/*
 * 中断当前语音轮次（DUPLEX 为整个持续会话），并建立本地播放和 Provider
 * 回调隔离围栏。远端失败不会削弱
 * 已经成功建立的本地隔离围栏；如果本地隔离失败，会话保持 ERROR 状态，以便
 * owner 重试清理。
 */
hap_status_t hap_voice_session_interrupt(
    hap_voice_session_t *session, uint32_t timeout_ms);
/* 线程安全地读取 VoiceSession 当前可观察状态。 */
hap_status_t hap_voice_session_get_state(
    const hap_voice_session_t *session,
    hap_voice_session_state_t *out_state);
/* 线程安全地读取 VoiceSession 最近一次记录的状态码。 */
hap_status_t hap_voice_session_get_last_status(
    const hap_voice_session_t *session, hap_status_t *out_status);
/* 停止 VoiceSession，并按依赖顺序静默 Source、Provider、Sink 和可选 KWS。 */
hap_status_t hap_voice_session_stop(hap_voice_session_t *session);

#ifdef __cplusplus
}
#endif

#endif
