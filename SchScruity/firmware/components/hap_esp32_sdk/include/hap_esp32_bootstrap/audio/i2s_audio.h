/*
 * ESP32 I2S Audio —— 平台 Bootstrap 层：直连 I2S 音频适配器
 *
 * 基于 ESP-IDF I2S 驱动（Standard Philips 模式）创建 AudioSource
 * 和/或 AudioSink，适用于直连型 I2S DAC / ADC 音频板。
 */
#ifndef HAP_ESP32_BOOTSTRAP_AUDIO_I2S_AUDIO_H
#define HAP_ESP32_BOOTSTRAP_AUDIO_I2S_AUDIO_H

#include <stdint.h>

#include <hap/audio.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_ESP32_I2S_ENDPOINT_CONFIG_VERSION UINT32_C(2)
#define HAP_ESP32_I2S_AUDIO_CONFIG_VERSION UINT32_C(3)

#define HAP_ESP32_I2S_SLOT_MASK_DEFAULT UINT32_C(0)
#define HAP_ESP32_I2S_SLOT_MASK_LEFT UINT32_C(1)
#define HAP_ESP32_I2S_SLOT_MASK_RIGHT UINT32_C(2)

typedef uint32_t hap_esp32_audio_playback_mode_t;

/*
 * 默认推荐用于交互式语音、按键音和实时生成音频；PCM 到达后立即写 I2S，
 * 可选小型有界队列，不等待整段回答。
 */
#define HAP_ESP32_AUDIO_PLAYBACK_STREAMING UINT32_C(0)
/* 仅在明确要求完整下载后再播放时使用；收到 EOS 后才开始写 I2S。 */
#define HAP_ESP32_AUDIO_PLAYBACK_BUFFER_UNTIL_EOS UINT32_C(1)

/* BUFFER_UNTIL_EOS 未指定容量时使用的默认回答时长。 */
#define HAP_ESP32_AUDIO_DEFAULT_EOS_BUFFER_MS UINT32_C(30000)
/* 交互式流式队列和整段回答缓冲的公开配置上限。 */
#define HAP_ESP32_AUDIO_MAX_STREAMING_QUEUE_MS UINT32_C(1000)
#define HAP_ESP32_AUDIO_MAX_EOS_BUFFER_MS UINT32_C(60000)

typedef struct hap_esp32_i2s_audio hap_esp32_i2s_audio_t;
/* 在缓冲区就绪或播放完成时报告对应的 Audio generation。 */
typedef void (*hap_esp32_i2s_audio_observer_fn)(void *user_data,
                                                uint64_t generation);

typedef struct {
  /* 已启用方向填写 sizeof(hap_esp32_i2s_endpoint_config_t) 和
   * HAP_ESP32_I2S_ENDPOINT_CONFIG_VERSION；省略方向时整个 Endpoint 全零。 */
  uint32_t size;
  uint32_t version;
  /* 端口和 GPIO 必须非负并符合实际硬件；0 是有效编号，不表示未配置。 */
  int32_t port;
  int32_t bclk_gpio;
  int32_t ws_gpio;
  int32_t data_gpio;
  /* 本直连 Adapter 要求 32-bit physical slot，不以 0 自动选择位宽。 */
  uint32_t physical_slot_bits;
  /* DEFAULT/0 等价于 LEFT；也可显式选择 LEFT 或 RIGHT。 */
  uint32_t slot_mask;
} hap_esp32_i2s_endpoint_config_t;

typedef struct {
  /* 填写 sizeof(hap_esp32_i2s_audio_config_t) 和 HAP_ESP32_I2S_AUDIO_CONFIG_VERSION。 */
  uint32_t size;
  uint32_t version;
  /* 方向及格式必须成对配置；省略方向时两者均全零，详见 create() 约束。 */
  hap_esp32_i2s_endpoint_config_t microphone;
  hap_esp32_i2s_endpoint_config_t speaker;
  hap_audio_format_t source_format;
  hap_audio_format_t sink_format;
  /* Source 启用时有效：采样右移位数为 0..30；0 表示不右移。 */
  uint32_t microphone_right_shift_bits;
  /*
   * 单次传输容量，单位为采样点，范围 1..16384；0 无默认值。
   * 超过该容量的 Sink 帧返回 BUFFER_TOO_SMALL；Source pull 每次最多返回
   * 该数量的采样点。它是单帧容量，不是播放队列时长。
   */
  uint32_t maximum_frame_samples;
  /*
   * 本组参数只控制 Audio Adapter 的本地 PCM 播放缓冲，与 Provider 的
   * player_buffer_size_bytes 是不同层的配置，不能用后者关闭本地队列。
   * STREAMING/0 边收边播；BUFFER_UNTIL_EOS 在收到 RESPONSE_EOS 并调用
   * AudioSink finish 后才播放。模式在创建时确定，不在运行中自动切换。
   * 两种策略都必须以 RESPONSE_EOS 和 AudioSink finish 为完成边界，不能用
   * 某次 player pump 返回 0 字节代替 EOS。
   * Sink 启用时，非法模式、容量或组合返回 HAP_ERROR_INVALID_ARGUMENT；
   * 分配缓冲失败返回 NO_MEMORY。运行时容量不足返回错误，不静默丢帧或回退。
   */
  hap_esp32_audio_playback_mode_t playback_mode;
  /*
   * STREAMING 下的队列容量，单位为毫秒，不是开始播放前必须等待的时长。
   * 0 关闭额外队列及播放 Worker，保留单帧传输缓冲并同步写 I2S；不关闭播放。
   * 非零值最大为 HAP_ESP32_AUDIO_MAX_STREAMING_QUEUE_MS，按 Sink 采样率
   * 换算后的容量必须至少容纳 maximum_frame_samples。BUFFER_UNTIL_EOS 下必须为 0。
   */
  uint32_t playback_queue_ms;
  /*
   * BUFFER_UNTIL_EOS 下的整句 PCM 容量，单位为毫秒。0 使用
   * HAP_ESP32_AUDIO_DEFAULT_EOS_BUFFER_MS（30 秒），不表示关闭缓冲；
   * 24 kHz、单声道、S16_LE 时默认容量约为 1.44 MB。
   * 非零值最大为 HAP_ESP32_AUDIO_MAX_EOS_BUFFER_MS，按 Sink 采样率换算后
   * 必须至少容纳 maximum_frame_samples。STREAMING 下必须为 0。
   */
  uint32_t eos_buffer_capacity_ms;
  /* 可选的缓冲就绪/播放完成观察回调；NULL 表示不接收对应通知。 */
  hap_esp32_i2s_audio_observer_fn on_buffer_ready;
  hap_esp32_i2s_audio_observer_fn on_playback_complete;
  /* 回调上下文为借用；使用回调时须保持有效直到 Adapter 销毁。 */
  void *observer_user_data;
} hap_esp32_i2s_audio_config_t;

/*
 * microphone 与 source_format 共同声明 Source 方向，speaker 与 sink_format
 * 共同声明 Sink 方向。未使用的方向必须将对应 Endpoint 和 Format 全部保持为零；
 * 只填写其中一个结构属于不完整配置，create() 返回 INVALID_ARGUMENT。至少配置一个
 * 方向。当前 Source 固定接受 16 kHz、单声道、S16_LE 和 32-bit physical slot；
 * Sink 固定接受 24 kHz、单声道、S16_LE 和 32-bit physical slot。
 * microphone_right_shift_bits 只在 Source 启用时校验；播放策略及其容量只在 Sink
 * 启用时校验，合法取值和组合见上方配置字段。
 *
 * Endpoint 的 slot_mask 可选择 LEFT 或 RIGHT；零值等价于 LEFT，以保持已有
 * Board 配置的行为。直连 Adapter 当前每个方向仍只采集或发送一个物理槽位。
 *
 * 此 Board-aware Adapter 只拥有已配置方向的 ESP-IDF I2S Channel；Sink 选择
 * 非零流式队列或 BUFFER_UNTIL_EOS 时还拥有播放 Worker。create() 只分配被动
 * 资源，不启动任何 I2S Channel。返回的 Source
 * 和 Sink 由 Composition 拥有；销毁 Adapter 前必须先销毁已取出的对象。未配置方向
 * 对应的 take_source()/take_sink() 返回 NOT_FOUND，并将输出置为 NULL。
 * 启动 Sink 只启动扬声器输出，
 * 启动 Source 只激活麦克风采集，使 Composition 能遵守 source-last 规则，避免
 * 过早打开麦克风。
 */
/*
 * 根据至少一个完整的方向配置创建被动 Adapter；未配置方向不占用 I2S Channel。
 * 成功时由调用方拥有 out_audio；失败时 out_audio 保持为 NULL。
 */
hap_status_t hap_esp32_bootstrap_i2s_audio_create(
    const hap_esp32_i2s_audio_config_t *config,
    hap_esp32_i2s_audio_t **out_audio);
/*
 * 从 Adapter 中转移 AudioSource 所有权；只能成功一次，未配置 Source 时返回
 * NOT_FOUND，失败时 out_source 保持为 NULL。
 */
hap_status_t hap_esp32_bootstrap_i2s_audio_take_source(
    hap_esp32_i2s_audio_t *audio, hap_audio_source_t **out_source);
/*
 * 从 Adapter 中转移 AudioSink 所有权；只能成功一次，未配置 Sink 时返回
 * NOT_FOUND，失败时 out_sink 保持为 NULL。
 */
hap_status_t hap_esp32_bootstrap_i2s_audio_take_sink(
    hap_esp32_i2s_audio_t *audio, hap_audio_sink_t **out_sink);
/*
 * 在已取出的 Source 和 Sink 均销毁后释放 Adapter；仍有对象存活时返回
 * INVALID_STATE，Adapter 和平台资源保持有效。
 */
hap_status_t hap_esp32_bootstrap_i2s_audio_destroy(
    hap_esp32_i2s_audio_t *audio);

#ifdef __cplusplus
}
#endif

#endif
