/*
 * Voice Session Bootstrap —— Composition 层：语音会话创建与销毁
 *
 * 定义 VoiceSession 配置并提供 create / destroy。
 */
#ifndef HAP_BOOTSTRAP_VOICE_SESSION_H
#define HAP_BOOTSTRAP_VOICE_SESSION_H

#include <stdint.h>

#include <hap/audio.h>
#include <hap/kws.h>
#include <hap/provider.h>
#include <hap/voice.h>
#include <hap/voice/activity_detector.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_VOICE_SESSION_CONFIG_VERSION UINT32_C(6)

/*
 * on_agent_text 是可选的下行文本消费入口，用于把 Agent 回复文本交给 Product。
 * 字段为 NULL 时 VoiceSession 不向 Product 投递文本。
 *
 * 投递时机：每轮对话恰好一条，发生在 Agent 回复文本完成时（早于下行音频
 * 开始播放）。文本是旁路信息，不改变 Session 状态，也不影响音频与收口时序。
 *
 * 载荷契约：text->data 为 UTF-8，不以 NUL 结尾且可含 U+0000，长度只能看
 * text->data_size_bytes（用 strlen 会读越界）；字节只借用到回调返回，消费方
 * 必须拷走，不得保存该指针。
 *
 * 线程契约（重要）：本回调在 Provider 的回调 Executor 上运行，与下行音频
 * 回调共用同一个有界 FIFO。因此回调内只允许做拷贝与置标志这类短操作，
 * 禁止任何阻塞 IO。
 *
 * 典型误用：在本回调内直接调 hap_display_set_scene() 刷屏。它内部会提交
 * 屏幕传输并等待硬件空闲（百毫秒量级的阻塞），会顶住 Provider 回调队列，
 * 进而拖累下行音频、造成播放卡顿。
 *
 * 正确做法：回调内 memcpy 到自己的 buffer 并置一个 pending 标志，立即返回；
 * 由产品自己的任务消费该标志，在那个上下文里调 hap_display_set_scene()。
 */
typedef struct {
  uint32_t size;
  uint32_t version;
  /*
   * Audio、Provider 和可选 KWS 均为借用依赖。调用方只负责先创建并保持它们有效；
   * 不得在 hap_voice_session_start() 前单独启动，因为 VoiceSession 负责绑定 Provider
   * 回调并按自身契约启动这些依赖。
   */
  hap_audio_source_t *source;
  hap_audio_sink_t *sink;
  hap_agent_provider_t *provider;
  /*
   * 单次 Source pull 的容量，单位为字节。应从 Source 格式和目标帧时长计算：
   * sample_rate_hz * channel_count * 2 bytes * frame_duration_ms / 1000。
   * PCM S16_LE 的结果必须为正偶数并位于公开上下限内。若 Source 按传入容量决定
   * 单次采集帧长，该帧的采集时长必须能在 pump/pump_uplink 调用的 timeout_ms 内
   * 完成；容量过大可能让正常工作的 Source 持续超时。不要用 Provider 网络分块
   * 大小或其他产品的常量代替该计算。
   */
  uint32_t uplink_buffer_size_bytes;
  /*
   * VoiceSession 内部回调、Provider 和 Sink 操作的有限等待预算。它不替代每次
   * pump/pump_uplink 调用传入的 Source pull 超时，也不用于推导上行帧容量。
   */
  uint32_t callback_timeout_ms;
  hap_agent_session_mode_t session_mode;
  hap_kws_engine_t *kws_engine;
  hap_agent_text_callback_fn on_agent_text;
  void *agent_text_user_data;
  /* 可选端上判停，默认 NULL + 0 禁用。仅 ordinary create 的 PTT + KWS 可用，
   * 不支持 TAP、DUPLEX 或 wake_interrupt。Detector 为独占借用，生命周期长于
   * Session；Source 须输出 16 kHz mono S16_LE。每轮先 reset，仅新 PCM 检测一次。
   * 检测到首个人声后按已检测采样点累计连续静音，再次有人声即清零；从未有人声
   * 不自动结束。endpoint_silence_ms 必须为正有限值，达到阈值后锁存一次，不再
   * pull；排空已取得的上行末帧后停止 Source，再提交 end_input。
   * 背压与等待不计入静音。
   * Provider 的原生块/混合帧会使判停保守延后，规则见 Detector SPI。
   * 轮次完成后重启 Source，下一次 IDLE pump 恢复 KWS；仍须持续调用 pump。
   */
  hap_voice_activity_detector_t *activity_detector;
  uint32_t endpoint_silence_ms;
  /* Optional completed user utterance, separate from on_agent_text. PTT/TAP
   * only; NULL disables forwarding. Uses the original Provider session ID and
   * the same borrowed UTF-8/copy-only executor contract described above.
   * Recognition is advisory and does not advance the voice state machine. */
  hap_agent_text_callback_fn on_recognition_text;
  void *recognition_text_user_data;
} hap_voice_session_config_t;

/*
 * VoiceSession 是 Processor/Consumer。所有依赖均为借用关系，生命周期必须长于
 * Session。create() 只构造对象，不启动 Audio 或 Provider Ingress。调用方不得预先
 * 启动这些借用依赖；start() 会先绑定 Provider 回调并启动 Provider，再启动 Sink；
 * 除非配置了可选 KWS Engine，否则保持 Source 未激活。
 * 配置 KWS 时，start() 会激活 Source + KWS，并且 Voice 始终是唯一的 Source
 * pull owner；begin_turn() 先隔离 KWS，再把后续 PCM 路由到 Provider。TAP 模式在
 * Provider 停止监听后先停止 Source，让共享 Codec 切换到扬声器播放；每轮完成后
 * 再激活 Source，供下一次 KWS 使用。端上判停 PTT 也按此顺序恢复本地 KWS。
 * interrupt() 立即隔离 Sink，建立 Provider
 * 回调屏障，然后再次隔离 Sink。stop() 按依赖顺序让 Source、Provider 和 Sink 静默。
 * stop 失败时保留所有仍处于活动状态的依赖，以便同一个 owner 重试。destroy()
 * 只接受从未启动或已经成功停止的 Session。
 *
 * 当前最小契约中的 AgentProvider 没有回调解绑操作，因此销毁 VoiceSession 后，
 * 已停止的 Provider 不得重新启动或重新绑定；owner 随后必须销毁该 Provider。
 */
/* 根据配置借用 Audio、Provider 和可选 KWS 依赖，创建一个被动 VoiceSession。 */
hap_status_t hap_bootstrap_voice_session_create(
    const hap_voice_session_config_t *config,
    hap_voice_session_t **out_session);
/*
 * 构造时选择会话期间的本地唤醒检测，支持 PTT/TAP/DUPLEX；kws_engine 必填。
 * 配置结构及借用关系与 create 相同，不支持运行时切换。Source 必须提供
 * 16 kHz mono S16_LE，并能与 Sink 同时运行；Composition 负责选择支持同时
 * 录放的平台适配器及必要的回声处理。本接口不检测硬件声学能力。
 * start 激活 Source/KWS，VoiceSession 是唯一 pull owner；不得再让 Listener
 * 或其他对象读取同一 Source。begin_turn 不关闭 KWS，PTT end_input 和 TAP
 * 断句只结束云端上行，Source 保持运行以供本地检测。
 * owner 在 IDLE、CAPTURING、WAITING_RESPONSE、PLAYING 中持续调用 pump。
 * 上行只将新采集帧交给 KWS 一次，不重复检测背压重试的 pending 帧；持续
 * 上行背压期间优先重试该帧，KWS 也随采集暂停。此路径不缓存唤醒后的抢话 PCM。
 * KWS 仍通过既有 Action Ingress 发布 VOICE_WAKE，不在音频回调中操作会话。
 * Product 将该 Action 转交 Voice owner：活动轮次先 interrupt，成功后
 * begin_turn；IDLE 直接 begin_turn。这取消当前回复并开始新轮次，不清空
 * 云端聊天历史。已入队 Action 不会因 interrupt 撤销，Product 应合并尚未
 * 消费的唤醒请求，不能把延迟通知当成新会话的第二次打断。
 * interrupt 保留本地采集，下一次 pump 恢复 KWS；stop 才停止所有借用依赖。
 * 此构造不会自动续接 TAP：是否在 IDLE 再开始一轮仍由 Product 决定。
 */
hap_status_t hap_bootstrap_voice_session_create_with_wake_interrupt(
    const hap_voice_session_config_t *config,
    hap_voice_session_t **out_session);
/* 销毁从未启动或已经成功停止的 VoiceSession，不销毁其借用依赖。 */
hap_status_t hap_bootstrap_voice_session_destroy(
    hap_voice_session_t *session);

#ifdef __cplusplus
}
#endif

#endif
