#ifndef HAP_BOOTSTRAP_AUDIO_PLAYBACK_H
#define HAP_BOOTSTRAP_AUDIO_PLAYBACK_H

#include <hap/audio/playback.h>
#include <hap/output/grant.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_AUDIO_PLAYBACK_CONFIG_VERSION UINT32_C(2)
typedef struct {
  uint32_t size;
  uint32_t version;
  hap_audio_sink_t *sink;
  uint32_t buffer_bytes; /* 非零，按 PCM 帧对齐；不缓存整个资源。 */
  uint32_t worker_stack_bytes; /* 0 为平台默认，字节。 */
  uint32_t request_timeout_ms; /* 每请求从接纳到排空的总预算，1..UINT32_MAX-1。 */
  hap_output_grant_t *output_grant; /* Optional, borrowed until destroy. */
} hap_audio_playback_config_t;
#define HAP_AUDIO_PLAYBACK_CONFIG_INITIALIZER(sink_) \
  {(uint32_t)sizeof(hap_audio_playback_config_t), \
   HAP_AUDIO_PLAYBACK_CONFIG_VERSION, (sink_), UINT32_C(2048), UINT32_C(0), \
   UINT32_C(10000), NULL}

/*
 * create 被动复制配置，独占借用停止的 Sink 到 destroy；需要真实 drain 支持，
 * 缺失返回 UNSUPPORTED。Sink 还必须提供受控 Audio 生命周期；start 分配执行
 * 资源，以 prepare/activate 启动 Sink，进入 IDLE；不播放。
 * Sink 被借用时外部只能 set/get_volume，不能 push/finish/drain/interrupt 或
 * 管理生命周期。音量与输出串行化，但不会取消请求。Source 由每次 play 借用。
 * stop 接受所有状态，阻止新请求并完成 Source 停止、Sink 取消/停止、Worker
 * 退出屏障后释放执行资源到 STOPPED；不销毁 Source/Sink。
 * start 回滚未完、stop 失败/超时均保持 QUIESCING、保留资源与借用，只允许
 * stop 重试和查询；迟到工作不得恢复输出。FAILED 仅表示请求清理已结束。
 * stop 的锁等待失败也须公开 QUIESCING，并保留运行/停止阶段最先记录的
 * 错误；后续清理错误不得覆盖它。成功 stop 清除该错误。
 * timeout_ms 是包括锁/排队/Provider 控制的总预算；请求超时后由运行器继续
 * 有界调度收尾：自动清理最多尝试 3 次且合计不超过 3 秒；耗尽后保留
 * QUIESCING，等待显式 stop 重新唤醒。每次 stop 以该次 timeout 为清理预算，
 * 同样最多尝试 3 次。重试耗尽返回本轮首个清理错误，保留 QUIESCING 和
 * 资源供下一次 stop；UINT32_MAX 也不在本轮清理失败后继续无限等待线程退出。
 * 本轮结果与持久 status.error 分开，迟到的旧轮失败不结束新一轮停止。
 * 不能因 timeout 或 cancel 提前释放底层借用。
 * 生命周期由 Composition 串行调用；stop 成功可重启。destroy 仅接受 STOPPED/
 * 未 start，失败保留对象，成功指针失效；有效 out 在 create 失败时为 NULL。
 * destroy 开始释放资源后只允许重试 destroy；依赖借用保持到最终成功。
 */
hap_status_t hap_bootstrap_audio_playback_create(
    const hap_audio_playback_config_t *config, hap_audio_playback_t **out_playback);
hap_status_t hap_bootstrap_audio_playback_start(
    hap_audio_playback_t *playback, uint32_t timeout_ms);
hap_status_t hap_bootstrap_audio_playback_stop(
    hap_audio_playback_t *playback, uint32_t timeout_ms);
hap_status_t hap_bootstrap_audio_playback_destroy(hap_audio_playback_t *playback);

#define HAP_AUDIO_PCM_SOURCE_CONFIG_VERSION UINT32_C(2)
typedef struct {
  uint32_t size;
  uint32_t version;
  hap_audio_format_t format;
  const uint8_t *data;
  uint32_t data_size_bytes;
  uint32_t repeat_count; /* 1..UINT32_MAX finite passes; bounded memory. */
} hap_audio_pcm_source_config_t;
#define HAP_AUDIO_PCM_SOURCE_CONFIG_INITIALIZER(format_, data_, bytes_) \
  {(uint32_t)sizeof(hap_audio_pcm_source_config_t), \
   HAP_AUDIO_PCM_SOURCE_CONFIG_VERSION, (format_), (data_), (bytes_), 1}
/*
 * 借用不可变、CPU 可读的 PCM（含映射 Flash）到 Source destroy；不整段复制。
 * data 非空、长度非零且按声道/sample 对齐，格式为 S16_LE；无隐式转换。
 * pull 复制到调用方缓冲，耗尽返回 END_OF_STREAM；start 重置读取位置。
 * Source 使用 hap/audio.h 的生命周期销毁；create 失败 out=NULL、无借用。
 */
hap_status_t hap_bootstrap_audio_pcm_source_create(
    const hap_audio_pcm_source_config_t *config, hap_audio_source_t **out_source);

#ifdef __cplusplus
}
#endif
#endif
