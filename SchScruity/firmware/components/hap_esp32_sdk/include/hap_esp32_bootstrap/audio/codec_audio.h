/* ESP32 Codec 音频 Bootstrap 适配器（当前内置实现：ES8311 播放 + ES7210 采集）。 */
#ifndef HAP_ESP32_BOOTSTRAP_AUDIO_CODEC_AUDIO_H
#define HAP_ESP32_BOOTSTRAP_AUDIO_CODEC_AUDIO_H

#include <stdint.h>

#include <hap/audio.h>
#include <hap_esp32_bootstrap/audio/i2s_audio.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_ESP32_CODEC_AUDIO_CONFIG_VERSION UINT32_C(3)

/* 未配置 IO 扩展器时，使用该值禁用扩展器上的功放门控。 */
#define HAP_ESP32_CODEC_AUDIO_NO_EXPANDER UINT32_MAX
/* borrowed_i2c_bus_handle 非空时，port/SDA/SCL 必须全部使用该哨兵。 */
#define HAP_ESP32_CODEC_AUDIO_I2C_CONFIG_UNUSED INT32_C(-1)

typedef struct hap_esp32_codec_audio hap_esp32_codec_audio_t;

typedef struct {
  /* 填写 sizeof(hap_esp32_codec_audio_config_t) 和 HAP_ESP32_CODEC_AUDIO_CONFIG_VERSION。 */
  uint32_t size;
  uint32_t version;
  /*
   * 控制面：Codec 和 IO 扩展器共享一个 I2C 主总线。
   * 自建总线时端口和 GPIO 必须非负；借用总线时三项均填写
   * HAP_ESP32_CODEC_AUDIO_I2C_CONFIG_UNUSED。
   */
  int32_t i2c_port;
  int32_t i2c_sda_gpio;
  int32_t i2c_scl_gpio;
  /* I2C 通信速度，单位为 Hz；自建或借用总线均必须大于 0，无零值默认。 */
  uint32_t i2c_clock_hz;
  /*
   * 可选的 ESP-IDF i2c_master_bus_handle_t，以 void * 形式借用，避免平台公开
   * Header 泄漏厂商类型。非空时 Adapter 只添加/删除自己的设备节点，从不删除
   * 总线；调用方必须保证总线存活到 Codec Adapter destroy 返回。
   */
  void *borrowed_i2c_bus_handle;
  /* 7-bit 地址（0..0x7f）只定位既定芯片；同地址不合并驱动，0 不自动探测、取默认值或禁用芯片。 */
  uint32_t dac_address;      /* ES8311 播放 Codec 地址 */
  uint32_t adc_address;      /* ES7210 采集 Codec 地址 */
  /* TCA9555 的 7-bit 地址；不用扩展器须填 HAP_ESP32_CODEC_AUDIO_NO_EXPANDER。 */
  uint32_t expander_address;
  /* 扩展器上的功放使能引脚，范围 0..15；基础 create 在禁用扩展器时忽略此值。 */
  uint32_t amplifier_enable_pin;
  /* 数据面：共享时钟树的单个全双工 I2S 控制器；端口与以下 GPIO 均须有效且非负。 */
  int32_t i2s_port;
  int32_t mclk_gpio;
  int32_t bclk_gpio;
  int32_t ws_gpio;
  int32_t din_gpio;  /* ADC 输出的麦克风数据 */
  int32_t dout_gpio; /* 发送到 DAC 的扬声器数据 */
  hap_audio_format_t source_format;
  hap_audio_format_t sink_format;
  /* 单次传输容量，单位为每声道采样点，范围 1..16384；0 无默认值。 */
  uint32_t maximum_frame_samples;
  /*
   * 基础 create/create_multichannel 的三项播放参数，沿用
   * hap_esp32_i2s_audio_config_t 同名字段的模式、零值、范围及错误约束，
   * 容量按本 Sink 实际采样率计算；不控制 Provider 的 player_buffer_size_bytes。
   * STREAMING + 两项容量均为 0 可关闭额外播放缓冲并逐帧写 I2S。
   * controlled_create 仅接受 STREAMING、eos_buffer_capacity_ms=0，可配置
   * 同范围的 playback_queue_ms；要求下方两个 Observer 和 user_data 均为 NULL。
   */
  hap_esp32_audio_playback_mode_t playback_mode;
  uint32_t playback_queue_ms;
  uint32_t eos_buffer_capacity_ms;
  /* 基础入口的两个观察回调可分别为 NULL；回调和借用上下文语义同 I2S 配置。 */
  hap_esp32_i2s_audio_observer_fn on_buffer_ready;
  hap_esp32_i2s_audio_observer_fn on_playback_complete;
  void *observer_user_data;
} hap_esp32_codec_audio_config_t;

/*
 * 本适配器要求板上同时存在独立的 ES8311 播放 Codec 和 ES7210 采集 Codec，
 * 不支持单颗 ES8311 同时采集和播放。两颗芯片由 I2C 控制，共享单个全双工
 * I2S 端口的 BCLK/WS，因此两个方向必须使用一致的线上时钟与帧格式。
 * 当前内置实现仅支持并验证了 16 kHz、单声道、PCM S16_LE；
 * 这是当前实现范围，不是所有 Codec 的通用硬件限制。
 * 单 ES8311、其他 Codec 或采样率通过 hap_extension/audio/provider.h 接入自定义
 * Audio Provider；使用对应驱动并统一持有 Codec、I2S 和共享时钟，不创建本适配器。
 * 当前已验证语音链路的智能体上行格式同为 16 kHz，避免上行重采样；当智能体
 * 产生更高采样率的下行音频时，由框架重采样到本音频接收端的采样率。
 *
 * create() 打开功放门控，通过 I2C 初始化两个 Codec 并分配全双工通道，但不启动
 * 通道。返回的 AudioSource 和 AudioSink 由组合层持有，必须先于适配器销毁；
 * playback_mode、容量、EOS、finish 和 interrupt 语义与 I2S 适配器完全一致。
 * BUFFER_UNTIL_EOS 使用本音频接收端的实际采样率计算 PCM 容量，因此默认 30 秒在
 * 16 kHz Codec 上约占 0.96 MB，而不是固定申请 1.44 MB。
 *
 * 默认由 Adapter 创建并销毁 I2C 总线。若 borrowed_i2c_bus_handle 非空，则
 * i2c_port/i2c_sda_gpio/i2c_scl_gpio 必须都为
 * HAP_ESP32_CODEC_AUDIO_I2C_CONFIG_UNUSED，i2c_clock_hz 仍声明设备节点速率；
 * Adapter 仅借用总线并释放自己添加的设备节点。
 */
hap_status_t hap_esp32_bootstrap_codec_audio_create(
    const hap_esp32_codec_audio_config_t *config,
    hap_esp32_codec_audio_t **out_audio);
#define HAP_ESP32_CODEC_AUDIO_MULTICHANNEL_CONFIG_VERSION UINT32_C(1)

/* Optional ES7210 four-input capture plus ES8311 mono playback. All fields
 * are copied. The nested V3 configuration retains its ABI; source_format
 * must be 16 kHz S16_LE / four channels, sink_format 16 kHz / mono.
 * Source samples are four consecutive halfwords in ESP-IDF DMA memory order,
 * with unity digital gain. Physical ADC-to-slot mapping must be measured for
 * the board/codec configuration; no microphone/reference order is inferred.
 * ADC inputs 1..4 are enabled and packed in a standard I2S 2 x 32-bit carrier.
 */
typedef struct {
  uint32_t size;
  uint32_t version;
  hap_esp32_codec_audio_config_t codec;
  /* Explicit DMA budget for each direction: 2..128 descriptors, 8..511
   * frames per descriptor. Each frame occupies 8 bytes per direction. */
  uint32_t dma_descriptor_count;
  uint32_t dma_frame_samples;
  /* Physical ADC1..ADC4 gain in dB: finite, 0..30 in 3 dB steps, plus
   * 34.5, 36 and 37.5. The reference gain is independently declared. */
  float adc_gain_db[4];
} hap_esp32_codec_audio_multichannel_config_t;

/* Passive create with the same ownership/take/destroy rules as V3.
 * Starting/stopping capture never mutes or changes the playback path.
 * Caller must continuously consume capture while using an echo canceller.
 * Does not create AEC or make a VoiceSession full duplex by itself. */
hap_status_t hap_esp32_bootstrap_codec_audio_create_multichannel(
    const hap_esp32_codec_audio_multichannel_config_t *config,
    hap_esp32_codec_audio_t **out_audio);

/* 转移公共 AudioSource 的所有权；只能成功一次。 */
hap_status_t hap_esp32_bootstrap_codec_audio_take_source(
    hap_esp32_codec_audio_t *audio, hap_audio_source_t **out_source);
/* 转移公共 AudioSink 的所有权；只能成功一次。 */
hap_status_t hap_esp32_bootstrap_codec_audio_take_sink(
    hap_esp32_codec_audio_t *audio, hap_audio_sink_t **out_sink);
/*
 * 两个端点均已销毁后，再销毁 Adapter。底层资源清理失败时返回错误并保留
 * Adapter；此后不能再领取端点，只能用同一指针重试 destroy。成功后指针失效。
 */
hap_status_t hap_esp32_bootstrap_codec_audio_destroy(
    hap_esp32_codec_audio_t *audio);

#define HAP_ESP32_CODEC_AUDIO_CONTROL_CONFIG_VERSION UINT32_C(3)
#define HAP_ESP32_CODEC_AUDIO_NO_PA_GPIO INT32_C(-1)
typedef struct {
  uint32_t size;
  uint32_t version;
  int32_t pa_gpio;
  uint32_t pa_active_level; /* 0 或 1。 */
  uint32_t capture_adc_channel; /* ES7210 的物理 ADC 通道，1..4，输出 mono。 */
  /* 0: selected mono ADC. 1: SDOUT1 ADC1+ADC2 plus digital TX reference.
   * In mode 1 source is interleaved [mic1,mic2,reference], sink mono, same
   * 16k/24k rate. Reference is copied before DMA auto-clear, scaled by the
   * confirmed DAC attenuation/mute; it is not taken from push receipt time.
   * Source pull needs capacity >=160 frames. One DMA period of capture delay
   * lets both directions' completion arrive before timestamp alignment.
   * UNKNOWN frame timestamp explicitly marks lost/unalignable reference or
   * capture overflow; an acoustic frontend must invalidate its current turn.
   * DMA timestamps establish digital timing; analog acoustic delay and gain
   * still require measurement. 12 bounded 160-frame blocks per direction
   * retain 80ms at 24k / 120ms at 16k across processing bursts, with no
   * full-track buffering. ADC1/2 must both be wired to microphones. */
  uint32_t digital_playback_reference;
  /* PA enable-to-audible settling time from the board amplifier specification.
   * 0: no additional wait. Each OFF->ON waits before the first PCM write;
   * the wait is cancellable and consumes push's timeout, not set_volume's. */
  uint32_t pa_startup_ms;
} hap_esp32_codec_audio_control_config_t;
#define HAP_ESP32_CODEC_AUDIO_CONTROL_CONFIG_INITIALIZER \
  {(uint32_t)sizeof(hap_esp32_codec_audio_control_config_t), \
   HAP_ESP32_CODEC_AUDIO_CONTROL_CONFIG_VERSION, HAP_ESP32_CODEC_AUDIO_NO_PA_GPIO, \
   UINT32_C(1), UINT32_C(1), 0, 0}
/*
 * 原生 GPIO PA + 硬件音量 + drain 的显式构造入口，返回相同端点领取/销毁模型。
 * base 必须为 v3、expander_address=NO_EXPANDER、amplifier_enable_pin=0，
 * STREAMING，eos_buffer_capacity_ms=0，两个 Observer 和 user_data=NULL。
 * playback_queue_ms=0 保持同步输出；非零值复用有界 PCM 队列与播放 Worker，
 * 范围及最小帧容量约束同 I2S 配置。队列容量不是起播或重新缓冲的阈值。
 * push 成功表示 PCM 已复制入队，finish/drain 成功仍要求队列与真实硬件排空；
 * interrupt/stop 取消旧代际、丢弃待播 PCM 并等待在途输出退出。超时后保留
 * 对象和输出屏障，调用方须重试清理。队列不接管 I2S、PA、硬件音量或数字参考。
 * 不接受扩展器/回调与此控制模型混配。共享总线约束沿用 base；源/汇均为
 * 16/24 kHz S16_LE，默认 mono；digital_playback_reference 按上述格式扩展采集。
 * ADC 通道由 Adapter 映射到正确 I2S slot，不能简单取
 * 错误左右声道。未接线 ADC 通道的选取由 Composition 对照板图负责。
 * ADC1/2 对应 SDOUT1 的左右 slot，ADC3/4 对应 SDOUT2 的左右 slot；din_gpio
 * 必须接到所选通道所在的 SDOUT。DMA 自动清零并以实际 TX 完成事件跨越
 * 整圈 DMA 及 FIFO/Codec 尾部后报告 drain；不能使用 finish 或写入完成代替。
 * create 仅保存配置；首个端点 start 准备共享 Codec/时钟，最后端点 stop
 * 释放运行资源，不重复初始化借用 Bus。PA 在首次输出前、硬件音量已应用且
 * Codec/I2S 就绪后使能；drain 完成/interrupt/stop/失败时关闭。采集不能因
 * 输出停止而失去共享时钟。端点提供受控 prepare/activate/stop，准备可失败并
 * 保留部分资源，stop 限时收尾；准备不启动 RX 或开启 PA，activate 非阻塞提交。
 * 端点从 prepare 开始占用共享硬件，包含未 activate 或部分准备失败的端点；
 * 其他端点 stop 不释放这份占用，最后一份占用在 stop 完整成功后释放。
 * Owner 的限时等待先结束时仍须保留对象，直到 start 回滚/stop 屏障完成。
 * Sink stop 接纳后禁止迟到的 push/finish/drain/音量操作重新使能输出，包含
 * 已被 Facade 接纳但尚未进入 Provider 的调用。stop 成功覆盖静音和 DMA
 * 尾部输出；另一端仍占用共享时钟时也必须满足，输出仅在重新激活后开放。
 * PA GPIO 归 Adapter 独占，Composition 从 create 成功到 destroy 成功不得
 * 再交给其他对象；create 失败不取得占用，也不操作 GPIO。首次 start 将 PA
 * 配置为输出且预置非有效电平，配置失败不得进入播放。stop 先关 PA，保留
 * GPIO 配置/占用供重启；destroy 最后释放配置和占用，不删除借用的 I2C Bus。
 * start/stop/destroy 清理失败时保留尚未释放的 GPIO 与资源，禁止其他对象接管；
 * 关闭 PA 失败必须向上报错，不能宣称安全关闭或释放完成。NO_PA_GPIO 不操作引脚。
 * set_volume 接受 0..100，仅端点启动后可用；成功表示 ES8311 硬件已执行，
 * 音量 0 使用 DAC mute 并关闭 PA，push 不解除静音；恢复非零音量时，只有
 * 仍在播放的响应才重新使能输出，空闲端点保持无输出。
 * 同步输出时 PA 启动等待使用 push 的 timeout_ms；使用队列时由 Worker 的
 * 有界写入预算覆盖，公开 push 预算用于入队背压。等待期间允许调音。若等待后因控制锁
 * 竞争耗尽预算，关闭 PA 并封闭输出，返回错误；保留端点供 stop/start 恢复。
 * 不用软件缩放冒充。get_volume 沿用基础 API，只返回逻辑保存值，不能用于
 * 确认硬件；确认必须检查 set_volume 的成功返回。寄存器写失败且无法确认/
 * 回滚时关闭 PA，成功重设前不得恢复输出；允许原地重试，不销毁 I2S、不取消
 * 正在排队的播放。失败不改变逻辑保存值；关闭 PA 也失败时按停止故障收尾。
 * Source/Sink 与 Adapter 生命周期失败均保留资源供 stop/destroy 重试。
 * 返回的 Sink 支持 hap_audio_sink_drain，不能仅凭 I2S write 返回判断排空。
 * 支持阻塞式 finish/drain；poll_finish 返回 HAP_ERROR_UNSUPPORTED，不能用于
 * 要求非阻塞 poll_finish 的 Voice Duplex 流程。
 */
hap_status_t hap_esp32_bootstrap_codec_audio_controlled_create(
    const hap_esp32_codec_audio_config_t *base,
    const hap_esp32_codec_audio_control_config_t *control,
    hap_esp32_codec_audio_t **out_audio);

/* Composition diagnostic: monotonically counts completed DMA blocks containing
 * nonzero PCM while the confirmed output gain permits sound. Does not estimate
 * admission/queue progress, imply drain, or identify a Playback request. A
 * serialized owner binds changes to its sole active request. Zero-volume and
 * silent PCM do not advance this counter. Controlled configurations support it
 * with or without digital reference retention; no allocation, no I/O, must not
 * race destroy. */
hap_status_t hap_esp32_bootstrap_codec_audio_get_signal_blocks(
    hap_esp32_codec_audio_t *audio, uint64_t *out_blocks);

#ifdef __cplusplus
}
#endif

#endif
