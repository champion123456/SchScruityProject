/*
 * Audio —— Product API 层：音频流 Source/Sink 和共享音频类型
 *
 * 定义平台无关的音频帧格式（PCM S16_LE）和两类音频端点：
 * AudioSource（Pull 模型）与 AudioSink（Push 模型）。
 */
#ifndef HAP_AUDIO_H
#define HAP_AUDIO_H

#include <stdint.h>

#include <hap/error.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_AUDIO_FORMAT_VERSION UINT32_C(1)
#define HAP_AUDIO_FRAME_VERSION UINT32_C(1)

/*
 * Audio 载荷大小和容量统一使用字节表示。S16_LE 是有符号、小端、交错排列的
 * PCM；单个声道的一个采样点固定占两个字节。Platform 和 Provider Adapter 在
 * 此边界校验本地表示，或将本地表示转换为该公共格式。
 */
typedef uint32_t hap_audio_sample_format_t;
#define HAP_AUDIO_SAMPLE_FORMAT_PCM_S16_LE UINT32_C(1)

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_audio_sample_format_t sample_format;
  uint32_t sample_rate_hz;
  uint32_t channel_count;
} hap_audio_format_t;

/*
 * 只预置头部字段的格式初始值：用于格式查询的输出结构，或需要预置头部的
 * 嵌套 format 字段。值字段留零，由被查询对象或调用方随后填写。
 */
#define HAP_AUDIO_FORMAT_INITIALIZER                                          \
  {(uint32_t)sizeof(hap_audio_format_t), HAP_AUDIO_FORMAT_VERSION,            \
   UINT32_C(0), UINT32_C(0), UINT32_C(0)}

/*
 * timestamp_us 表示第一个采样点对应的本地单调时钟时间戳，0 是合法值。
 */
#define HAP_AUDIO_TIMESTAMP_UNKNOWN_US UINT64_MAX

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_audio_format_t format;
  uint64_t timestamp_us;
  const uint8_t *data;
  uint32_t data_size_bytes;
} hap_audio_frame_t;

/*
 * 合法 PCM 帧的 data 非 NULL、字节数非零；S16_LE 的字节数还必须为偶数。
 * 空帧非法，且永远不表示流结束。输入必须使用当前 size 和当前 version；
 * 未来版本返回 UNSUPPORTED，结构体大小不足返回 INVALID_ARGUMENT。
 */

typedef struct hap_audio_source hap_audio_source_t;
typedef struct hap_audio_sink hap_audio_sink_t;

/*
 * 超时值使用相对毫秒：0 表示不等待，有限值表示最多等待指定时长，
 * WAIT_FOREVER 表示没有截止时间。
 */
#define HAP_AUDIO_NO_WAIT_MS UINT32_C(0)
#define HAP_AUDIO_WAIT_FOREVER_MS UINT32_MAX

/*
 * Source 生命周期为 CREATED/STOPPED -> RUNNING -> STOPPED。owner 必须串行调用
 * start、stop 和 destroy；pull 可以在普通任务中执行，但禁止从 ISR 调用。
 * 普通 Provider 重复 start/stop，以及在运行状态下 destroy，均返回 INVALID_STATE。
 * 受控 Provider 的 start 失败可能保留部分准备，只允许 stop 收尾；stop 幂等，
 * 失败后禁止数据操作且可重试。destroy 开始释放资源后只允许重试 destroy。
 * 查询格式前，调用方必须用 HAP_AUDIO_FORMAT_INITIALIZER（或完全等价的方式）
 * 初始化 out_format。
 */
/* 查询 AudioSource 输出的固定音频格式。 */
hap_status_t hap_audio_source_get_format(const hap_audio_source_t *source,
                                         hap_audio_format_t *out_format);
/* 启动 AudioSource，使其进入可拉取音频帧的 RUNNING 状态。 */
hap_status_t hap_audio_source_start(hap_audio_source_t *source);

/*
 * 从 AudioSource 最多拉取一帧音频。调用方拥有 buffer 和 out_frame。
 * 返回 HAP_OK 时，data 指向 buffer，并在调用方保持 buffer 有效期间持续有效。
 * 有限 Source 耗尽返回 HAP_ERROR_END_OF_STREAM（正常结束，不是 I/O 故障），
 * 在本次运行内后续 pull 仍返回 EOS；Source 保持 RUNNING，Owner 仍需 stop。
 * EOS 和其他非 HAP_OK 返回均将合法 out_frame 清为 data=NULL、data_size_bytes=0、
 * timestamp_us=HAP_AUDIO_TIMESTAMP_UNKNOWN_US，保留 size/version/format。
 * 禁止 HAP_OK 空帧；实时 Source 暂无数据用 TIMEOUT/WOULD_BLOCK，不能用 EOS。
 * stop/start 开启新一轮，是否重放由 Source 的资源合同决定；PCM Source 重头读。
 * stop 会取消阻塞中的 pull，并隔离上一运行 generation 已排队的数据。
 */
hap_status_t hap_audio_source_pull(hap_audio_source_t *source,
                                   uint8_t *buffer,
                                   uint32_t capacity_bytes,
                                   hap_audio_frame_t *out_frame,
                                   uint32_t timeout_ms);
/* 停止 AudioSource，并取消或隔离本轮仍在等待的数据。 */
hap_status_t hap_audio_source_stop(hap_audio_source_t *source);
/* 销毁处于 CREATED 或 STOPPED 状态的 AudioSource。 */
hap_status_t hap_audio_source_destroy(hap_audio_source_t *source);

/*
 * Sink 的生命周期、格式查询初始化要求和调用上下文规则与 AudioSource 相同。
 */
/* 查询 AudioSink 接受的固定音频格式。 */
hap_status_t hap_audio_sink_get_format(const hap_audio_sink_t *sink,
                                       hap_audio_format_t *out_format);
/* 启动 AudioSink，使其进入可接收音频帧的 RUNNING 状态。 */
hap_status_t hap_audio_sink_start(hap_audio_sink_t *sink);

/*
 * 向 AudioSink 推送一帧音频。frame 及其载荷只在本次调用期间被借用。
 * HAP_OK 表示 Sink 已同步消费数据或完成深拷贝；失败时不修改调用方数据。
 * 音频帧按 push 顺序播放，时间戳不会改变播放顺序。
 */
hap_status_t hap_audio_sink_push(hap_audio_sink_t *sink,
                                 const hap_audio_frame_t *frame,
                                 uint32_t timeout_ms);

/*
 * 标记当前逻辑 PCM 响应结束。流式 Sink 可以立即完成；缓冲型 Sink 只有在此前
 * 接受的所有帧都离开 EOS 暂存区并由播放路径接管后才返回 HAP_OK，可听音频仍可
 * 异步排空。RUNNING 状态下没有暂存数据时，finish 是幂等操作；它不会使用空
 * AudioFrame 充当 EOS。有限超时到期后，缓冲型 Sink 会隔离本次逻辑响应，
 * 丢弃尚未进入播放路径的数据并返回 HAP_ERROR_TIMEOUT；后续响应使用新的
 * generation。
 */
hap_status_t hap_audio_sink_finish(hap_audio_sink_t *sink,
                                   uint32_t timeout_ms);

/*
 * Seal EOS and poll output completion without waiting for queued audio.
 * WOULD_BLOCK preserves all pending samples; retry until OK or interrupt.
 * Do not push more samples after the first poll until OK/interrupt.
 * Completion means all accepted PCM has reached the playback driver; it does
 * not claim a measured acoustic end.
 * If the Provider has no poll_finish operation, a RUNNING Sink returns
 * HAP_ERROR_UNSUPPORTED; the Framework does not fall back to the potentially
 * blocking hap_audio_sink_finish operation.
 */
hap_status_t hap_audio_sink_poll_finish(hap_audio_sink_t *sink);

/*
 * 中断当前播放。interrupt 在运行状态下是幂等操作；它会取消阻塞中的写入，并形成
 * generation 屏障。成功返回后，旧 generation 中已排队或正在处理的音频都不能再产生
 * 输出。stop 在进入 STOPPED 前提供相同的取消和 generation 屏障。
 */
hap_status_t hap_audio_sink_interrupt(hap_audio_sink_t *sink);
/* 停止 AudioSink，并为当前 generation 建立取消和输出隔离屏障。 */
hap_status_t hap_audio_sink_stop(hap_audio_sink_t *sink);
/* 销毁处于 CREATED 或 STOPPED 状态的 AudioSink。 */
hap_status_t hap_audio_sink_destroy(hap_audio_sink_t *sink);

/*
 * 逻辑下行音量使用 [0, 100] 归一化刻度。0 表示静音，100 表示该 Sink 的满量程；
 * 大于 100 返回 INVALID_ARGUMENT。Framework 持有音量状态；同一 Sink 的音量
 * 会跨 stop/start 保留，并在下次启动时由 Backend 应用。
 *
 * 运行时 set_volume 会转发给 Sink Provider；未挂接 set_volume 操作的 Provider
 * 返回 HAP_ERROR_UNSUPPORTED。set 仅在 STARTED 状态可用，其他生命周期状态返回
 * HAP_ERROR_INVALID_STATE。set 失败不更新保存值；get 在销毁之外的状态下读取保存的
 * 逻辑值，不读取硬件，也不证明最近一次失败后硬件状态仍与之相同。首次设置前
 * 返回默认值。硬件 Provider 的 set 成功必须确认已执行；不得仅入队就报成功。
 * 两个接口都不能从 ISR 调用；Provider 自行决定内部同步方式。
 */
#define HAP_AUDIO_SINK_VOLUME_MAX UINT32_C(100)
#define HAP_AUDIO_SINK_VOLUME_DEFAULT UINT32_C(100)

/* 设置 AudioSink 的逻辑音量，并在运行时转发给 Sink Provider。 */
hap_status_t hap_audio_sink_set_volume(hap_audio_sink_t *sink, uint32_t volume,
                                       uint32_t timeout_ms);
/* 读取 Framework 为 AudioSink 保存的当前逻辑音量。 */
hap_status_t hap_audio_sink_get_volume(const hap_audio_sink_t *sink,
                                       uint32_t *out_volume);

/*
 * 有限响应的真实输出排空屏障：先 finish 成功，再 drain。HAP_OK 覆盖软件队列、
 * DMA/I2S 和 Provider 可观察的 Codec 输出尾部，不等于最后一次 push 返回。
 * timeout_ms 覆盖整次等待；TIMEOUT 不取消/释放该轮数据，可重试 drain，或由
 * interrupt/stop 建立取消屏障。没有 drain 能力返回 UNSUPPORTED，禁止固定
 * 延时或 finish 代替。Lifecycle Owner 串行 finish/drain/push；stop/interrupt
 * 可取消等待，旧 drain 返回 CANCELLED，不能观察到下一代完成。
 * drain 与取消按完成屏障串行裁决：排空先完成返回 HAP_OK；取消先成立返回
 * CANCELLED。interrupt/stop 返回 HAP_OK 前须让旧 drain 调用退出，并丢弃尚未
 * 播放数据、停止 DMA/Codec 旧尾部输出及其回调。interrupt 后 Sink 仍 RUNNING，
 * 可接收新响应；stop 成功后 STOPPED，须 start 才能使用。取消/停止失败不代表
 * 屏障成立，保留资源、阻止新响应，允许重试 interrupt/stop；不能 destroy。
 */
hap_status_t hap_audio_sink_drain(hap_audio_sink_t *sink, uint32_t timeout_ms);

#ifdef __cplusplus
}
#endif

#endif
