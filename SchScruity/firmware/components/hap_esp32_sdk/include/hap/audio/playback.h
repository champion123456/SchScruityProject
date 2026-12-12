#ifndef HAP_AUDIO_PLAYBACK_H
#define HAP_AUDIO_PLAYBACK_H

#include <hap/audio.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct hap_audio_playback hap_audio_playback_t;
typedef uint32_t hap_audio_playback_state_t;
#define HAP_AUDIO_PLAYBACK_STOPPED UINT32_C(0)
#define HAP_AUDIO_PLAYBACK_IDLE UINT32_C(1)
#define HAP_AUDIO_PLAYBACK_PLAYING UINT32_C(2)
#define HAP_AUDIO_PLAYBACK_QUIESCING UINT32_C(3)
#define HAP_AUDIO_PLAYBACK_DRAINED UINT32_C(4)
#define HAP_AUDIO_PLAYBACK_INTERRUPTED UINT32_C(5)
#define HAP_AUDIO_PLAYBACK_FAILED UINT32_C(6)
#define HAP_AUDIO_PLAYBACK_STATUS_VERSION UINT32_C(2)
typedef struct {
  uint32_t size;
  uint32_t version;
  hap_audio_playback_state_t state;
  uint64_t request_id;
  hap_status_t error;
  uint64_t submitted_frames; /* Successful PCM submissions, not a DAC clock. */
} hap_audio_playback_status_t;
#define HAP_AUDIO_PLAYBACK_STATUS_INITIALIZER \
  {(uint32_t)sizeof(hap_audio_playback_status_t), \
   HAP_AUDIO_PLAYBACK_STATUS_VERSION, HAP_AUDIO_PLAYBACK_STOPPED, \
   UINT64_C(0), HAP_OK, 0}

/*
 * play 非阻塞接纳一个停止的、有限的 Source，不启动 I/O。格式须与 Sink
 * 完全相同；成功返回非零且对象存活期间不复用的 request_id，并借用 Source
 * 到该请求终态或 Bootstrap stop 成功。拒绝时 out_request_id=0、不借用。
 * 同时只允许一个请求，PLAYING/QUIESCING 返回 WOULD_BLOCK；没有排队/替换。
 * Source 必须提供受控 Audio 生命周期，缺失返回 UNSUPPORTED。Source 准备
 * 计入请求预算，准备完成后与取消接纳串行检查，才提交非阻塞激活。
 * 仅 IDLE/DRAINED/INTERRUPTED 可接纳；FAILED 须先 stop/start 恢复。
 * 运行器依次 start Source、pull/push、在 END_OF_STREAM 后 finish、drain、
 * stop Source。DRAINED 覆盖真实输出排空、Source 停止和所有请求数据的归还。
 * QUIESCING 保留借用、阻止新请求；清理完成才发布 FAILED/INTERRUPTED。
 * 失败立即取消本轮输出，不把送完 PCM/finish 成功当作 DRAINED。
 * 有限 Source 按基础 Audio SPI 用 END_OF_STREAM 正常结束；out_frame 的
 * data=NULL、data_size_bytes=0，保留头部，时间为 UNKNOWN；不接受 HAP_OK 空帧。
 * 新请求不播放上一轮残留；是否重新读取同一资源由所选 Source 的合同决定。
 * cancel 非阻塞接纳；旧 ID 返回 NOT_FOUND，同一终态 ID 幂等成功；取消和
 * 自然结束串行决定唯一终态：Framework 确认 drain 成功与取消接纳互斥；
 * 取消先被接纳则中断，drain 先被确认则后续取消不改变 DRAINED 的选择。
 * Source 停止失败仍可使该请求 FAILED，确认排空不跳过资源归还屏障。
 * CANCELLED 仅在运行器主动取消，或 prepare 实际观察到 operation 取消时
 * 才是正常中断；Provider 自发返回 CANCELLED 保留为故障，迟到的 cancel
 * 不会改写其来源，收尾完成后发布 FAILED。
 * stop 成功清除 request_id/error/取消状态，旧 ID 返回 NOT_FOUND；ID 计数不重置。
 * get_status 是线程安全值快照，终态保留到下一次接纳/stop，不从音频线程
 * 进入 Product。Product 可在共享 Input Runtime/既有串行 tick 查询并按 ID
 * 消费一次；查询与 destroy 不得并发。所有接纳失败均无副作用。
 */
hap_status_t hap_audio_playback_play(hap_audio_playback_t *playback,
    hap_audio_source_t *source, uint64_t *out_request_id);
/* With a configured grant, play() uses id=0 and is rejected. This entry checks
 * the immutable lease at admission, Source start, each <=10ms PCM submission
 * and drain. Expiry/revocation interrupts and crosses the Sink barrier;
 * it is a normal INTERRUPTED outcome. An output owner never substitutes a
 * newer grant id. Hardware already queued may take its cancellation latency.
 * Without a configured grant only id=0 is valid. */
hap_status_t hap_audio_playback_play_authorized(hap_audio_playback_t *,
    hap_audio_source_t *, uint64_t grant_id, uint64_t *out_request_id);
/* Ramp the final S16 PCM to zero over 1..2000ms, then interrupt this request.
 * Hardware volume is unchanged. A stalled Source is cancelled at the same
 * monotonic deadline. Natural EOS can finish earlier. Repeated fade calls do
 * not extend the first deadline; cancel/stop always override the fade. */
hap_status_t hap_audio_playback_fade_out(hap_audio_playback_t *, uint64_t request_id,
                                      uint32_t duration_ms);
hap_status_t hap_audio_playback_cancel(hap_audio_playback_t *playback,
    uint64_t request_id);
hap_status_t hap_audio_playback_get_status(hap_audio_playback_t *playback,
    hap_audio_playback_status_t *out_status);

#ifdef __cplusplus
}
#endif
#endif
