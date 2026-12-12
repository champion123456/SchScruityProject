/*
 * Audio Provider SPI —— Extension 层：音频 Source/Sink 后端实现接口
 *
 * 面向实现音频 Provider 的平台/第三方开发者，不面向 Product。
 * 定义 AudioSource 和 AudioSink 的 Backend Ops 和创建函数。
 */
#ifndef HAP_EXTENSION_AUDIO_PROVIDER_H
#define HAP_EXTENSION_AUDIO_PROVIDER_H

#include <stdint.h>

#include <hap/audio.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_AUDIO_SOURCE_PROVIDER_OPS_VERSION UINT32_C(1)
#define HAP_AUDIO_SOURCE_PROVIDER_CONFIG_VERSION UINT32_C(1)
#define HAP_AUDIO_SINK_PROVIDER_OPS_VERSION UINT32_C(3)
#define HAP_AUDIO_SINK_PROVIDER_CONFIG_VERSION UINT32_C(1)

/* Provider 的通用生命周期操作，用于 start、stop、interrupt 或 destroy。 */
typedef hap_status_t (*hap_audio_provider_lifecycle_fn)(void *context);
/*
 * 从 AudioSource Provider 拉取一帧音频，并写入调用方提供的缓冲区。
 * HAP_OK 必须是非空帧；有限 Source 耗尽返回 HAP_ERROR_END_OF_STREAM，在
 * 本轮后续 pull 保持 EOS，直至 stop。EOS 不自动释放资源或停止 Provider。
 * EOS/错误清空合法 out_frame 的 data/data_size_bytes，并设置 UNKNOWN 时间，
 * 不清除 size/version/format。实时数据尚未到达用 TIMEOUT/WOULD_BLOCK。
 * stop 取消阻塞 pull，返回 CANCELLED；下一次 start 不继承上一轮 EOS。
 */
typedef hap_status_t (*hap_audio_source_provider_pull_fn)(
    void *context, uint8_t *buffer, uint32_t capacity_bytes,
    hap_audio_frame_t *out_frame, uint32_t timeout_ms);
/* 向 AudioSink Provider 推送一帧借用的音频数据。 */
typedef hap_status_t (*hap_audio_sink_provider_push_fn)(
    void *context, const hap_audio_frame_t *frame, uint32_t timeout_ms);
/* 通知 AudioSink Provider 当前逻辑响应已经结束，并推进显式排空。 */
typedef hap_status_t (*hap_audio_sink_provider_finish_fn)(
    void *context, uint32_t timeout_ms);
/*
 * Sink 音量转发接口，在 Ops v2 中新增。无法处理该请求的 Backend 必须返回
 * HAP_ERROR_UNSUPPORTED，使 Framework 向 Product 暴露相同状态。Ops 表中的
 * NULL 等价于 UNSUPPORTED。
 */
typedef hap_status_t (*hap_audio_sink_provider_set_volume_fn)(
    void *context, uint32_t volume, uint32_t timeout_ms);

/*
 * AudioSource Provider 契约
 * ------------------------
 * 返回的 AudioSource 是公共 Facade。provider_context 为借用关系，生命周期必须
 * 长于 Facade。start() 同时完成准备和 Source 激活，因此 Composition 只能在所有
 * 下游消费者就绪后调用。stop() 同时完成静默、取消/排空屏障和资源停止；返回
 * HAP_OK 后，上一 generation 的 pull 不能继续阻塞，也不能再发布音频帧。
 * destroy() 只释放该 Source 或 Sink 对应的 Provider 自有状态；独占 Context
 * 可在此释放，仍被其他端点借用的共享 provider_context 必须保留。
 * destroy 一旦开始，即使返回失败也仅允许重试 destroy，不得重新启动或借用。
 *
 * 从 Facade 视角看，start() 是原子操作：失败时 Provider 回滚部分激活，并保持
 * 可安全重试。stop() 失败时保持所有权和运行状态，使 Lifecycle Owner 可以重试
 * 屏障；stop() 成功后可以再次 start()。
 *
 * 生命周期调用由 Lifecycle Owner 串行执行。pull() 可以在 Worker Task 中与 stop()
 * 并发执行，Provider 必须实现所需的取消屏障。Provider 回调禁止直接进入 Product
 * 代码。
 */
typedef struct {
  uint32_t size;
  uint32_t version;
  /* 准备并激活 AudioSource。 */
  hap_audio_provider_lifecycle_fn start;
  /* 从活动 Source 拉取一帧音频。 */
  hap_audio_source_provider_pull_fn pull;
  /* 停止 Source，并建立取消与数据隔离屏障。 */
  hap_audio_provider_lifecycle_fn stop;
  /* 释放该 Source 对应的 Provider 自有状态。 */
  hap_audio_provider_lifecycle_fn destroy;
} hap_audio_source_provider_ops_t;

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_audio_format_t format;
  const hap_audio_source_provider_ops_t *operations;
  /* 必须非 NULL；有效期须覆盖对应 AudioSource 的销毁过程。 */
  void *provider_context;
} hap_audio_source_provider_config_t;

/*
 * 根据 config 创建 AudioSource，并复制 operations 指向的操作表和 format。
 * 成功后调用方拥有 *out_source。失败时，若 out_source 非 NULL，则将
 * *out_source 置为 NULL；config->provider_context 的所有权仍归调用方。
 * config->provider_context 为 NULL 时返回 HAP_ERROR_INVALID_ARGUMENT。
 */
hap_status_t hap_audio_source_provider_create(
    const hap_audio_source_provider_config_t *config,
    hap_audio_source_t **out_source);

/*
 * AudioSink Provider 契约
 * ----------------------
 * provider_context 为借用关系，生命周期必须长于 Facade。start() 必须在任何
 * Source 激活前准备好 Sink。interrupt() 是 generation 屏障。stop() 按 Sink 契约
 * 取消阻塞写入、排空或取消已接受工作，并释放运行资源。stop() 返回 HAP_OK 后，
 * 旧 generation 的输出或回调都不能到达已经停止的下游对象。destroy() 遵循与
 * AudioSource destroy() 相同的共享 Context 规则。start/stop 失败遵循与
 * AudioSource 相同的回滚和重试规则；finish() 是 EOS 与暂存移交操作，
 * interrupt() 是显式取消围栏。
 */
typedef struct {
  uint32_t size;
  uint32_t version;
  /* 准备并激活 AudioSink。 */
  hap_audio_provider_lifecycle_fn start;
  /* 向活动 Sink 推送一帧音频。 */
  hap_audio_sink_provider_push_fn push;
  /* 标记逻辑响应结束并推进排空。 */
  hap_audio_sink_provider_finish_fn finish;
  /* 取消当前 generation，并阻止旧音频继续输出。 */
  hap_audio_provider_lifecycle_fn interrupt;
  /* 停止 Sink，并释放运行期资源。 */
  hap_audio_provider_lifecycle_fn stop;
  /* 释放该 Sink 对应的 Provider 自有状态。 */
  hap_audio_provider_lifecycle_fn destroy;
  /*
   * v2 新增的可选接口。旧版 Ops 表（version==1）或 set_volume 为 NULL 的 v2
   * Ops 表会使 hap_audio_sink_set_volume 返回 HAP_ERROR_UNSUPPORTED。
   * Framework 通过 operations->version/size 检测尾部字段，保持 v1/v2 操作表兼容。
   */
  hap_audio_sink_provider_set_volume_fn set_volume;
  /* v3: seal EOS and poll without waiting or discarding pending samples. */
  hap_audio_provider_lifecycle_fn poll_finish;
} hap_audio_sink_provider_ops_t;

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_audio_format_t format;
  const hap_audio_sink_provider_ops_t *operations;
  /* 必须非 NULL；有效期须覆盖对应 AudioSink 的销毁过程。 */
  void *provider_context;
} hap_audio_sink_provider_config_t;

/*
 * 根据 config 创建 AudioSink，并复制 operations 指向的操作表和 format。
 * 成功后调用方拥有 *out_sink。失败时，若 out_sink 非 NULL，则将
 * *out_sink 置为 NULL；config->provider_context 的所有权仍归调用方。
 * config->provider_context 为 NULL 时返回 HAP_ERROR_INVALID_ARGUMENT。
 */
hap_status_t hap_audio_sink_provider_create(
    const hap_audio_sink_provider_config_t *config,
    hap_audio_sink_t **out_sink);

#define HAP_AUDIO_DRAINABLE_SINK_CONFIG_VERSION UINT32_C(1)
typedef struct {
  uint32_t size;
  uint32_t version;
  hap_audio_sink_provider_config_t sink;
  hap_status_t (*drain)(void *context, uint32_t timeout_ms);
} hap_audio_drainable_sink_config_t;
#define HAP_AUDIO_DRAINABLE_SINK_CONFIG_INITIALIZER(sink_, drain_) \
  {(uint32_t)sizeof(hap_audio_drainable_sink_config_t), \
   HAP_AUDIO_DRAINABLE_SINK_CONFIG_VERSION, (sink_), (drain_)}
/*
 * 显式声明真实排空支持，drain 必填；Context/基础 Ops 所有权同普通 Sink。
 * drain 使用 sink.provider_context，HAP_OK 须满足 hap_audio_sink_drain 的全部
 * 输出屏障；超时不提前结束借用，interrupt/stop 成功后才能取消旧轮数据。
 * Provider drain 可与 interrupt/stop 并发；取消必须能唤醒 drain，不能等待
 * 自己持锁阻塞的 drain。排空屏障先完成可返回 HAP_OK，否则取消后返回 CANCELLED。
 * interrupt/stop 成功前，Provider 的 drain 等待者须退出，队列中未播放数据
 * 丢弃，旧 DMA/Codec 输出和完成回调均停止；Facade 再等待公共 drain 调用退出。
 * Facade 会在关闭接纳后调用 interrupt 取消在途操作，等所有已接纳数据调用
 * 退出后再次调用 interrupt 建立最终输出屏障，才重新开放接纳；Provider 的
 * interrupt 必须幂等。两次控制及中间等待共用一次公开调用的超时预算。
 * interrupt 成功保留运行资源供新响应，stop 成功释放运行资源供重新 start。
 * interrupt/stop 失败则保留资源/借用，不接纳新 push/finish/drain，允许
 * interrupt/stop 重试；已启动对象在 stop 成功前不能 destroy。未启动对象
 * 仍可直接 destroy。drain 自身超时允许重试同轮 drain，不应用控制失败的
 * 禁入规则；超时本身不等于取消，更不等于排空完成。
 * Provider 可用硬件完成事件或有依据的输出计数实现，不得伪装排空成功。
 * create 复制全部配置，失败 out=NULL，不接管共享 Context。
 * set_volume 若提供，失败不更新 Facade 的逻辑保存值；get_volume 仍读取该
 * 保存值，不能视为硬件状态查询。硬件执行失败的 Provider 须阻止未知音量的
 * 输出，直到成功重设；set 成功表示实际执行完成，不能以异步接纳冒充。
 */
hap_status_t hap_audio_drainable_sink_provider_create(
    const hap_audio_drainable_sink_config_t *config, hap_audio_sink_t **out_sink);

/* 限时运行器使用的控制 SPI。check 返回剩余毫秒或 CANCELLED/TIMEOUT；
 * operation 及其 context 只借用到 prepare 返回，不能保存供后台使用。
 * prepare 必须在预算内返回，长操作分片检查 check；只准备资源，不启动
 * Source 数据流、不开启可听输出。失败可保留部分资源，由 stop 收尾。
 * activate 是严格非阻塞的提交：不分配资源、不等待硬件/锁/线程。Framework
 * 在取消检查与同一接纳互斥区内调用它。已开始的提交属于在途工作，成功 stop
 * 是其最终屏障；被取消或超时的 prepare 不得在后台迟到提交。
 * stop/interrupt 必须在 timeout_ms 内返回；失败保留资源并可重试。stop 同样
 * 接受部分 prepare、activate 失败以及已停稳对象。Sink interrupt 取消阻塞
 * push/finish/drain，保持已准备资源；Source 的 interrupt 必须为 NULL。
 * 实现可采用原生异步、可取消 I/O 等策略，不要求独立 Worker。
 */
#define HAP_AUDIO_PROVIDER_CONTROL_VERSION UINT32_C(1)
#define HAP_AUDIO_OPERATION_VERSION UINT32_C(1)
typedef struct {
  uint32_t size;
  uint32_t version;
  void *context;
  hap_status_t (*check)(void *context, uint32_t *out_remaining_ms);
} hap_audio_operation_t;
#define HAP_AUDIO_OPERATION_INITIALIZER(context_, check_) \
  {sizeof(hap_audio_operation_t), HAP_AUDIO_OPERATION_VERSION, (context_), (check_)}
typedef struct {
  uint32_t size;
  uint32_t version;
  hap_status_t (*prepare)(void *context, const hap_audio_operation_t *operation);
  hap_status_t (*activate)(void *context);
  hap_status_t (*stop)(void *context, uint32_t timeout_ms);
  hap_status_t (*interrupt)(void *context, uint32_t timeout_ms);
} hap_audio_provider_control_t;

/* 复制基础配置和 control；Context 所有权规则同基础 Factory。
 * 必填 prepare/activate/stop，Sink 还必填 interrupt 和真实 drain。
 * 基础 Ops 的 start/stop（以及 Sink interrupt）不使用，可为 NULL；数据操作
 * 与 destroy 仍必填，不要求第三方同时实现两套生命周期。
 * 返回相同 Audio Facade；其 start 失败后须 stop，不可直接重试 start/destroy。
 * 普通同步 start 使用相同 prepare/activate；限时运行器通过同一控制 SPI 驱动。
 * 未提供此控制能力的普通 Provider 仍可直接使用 Audio API，但 Listener 和
 * Playback 拒绝接纳，返回 UNSUPPORTED，不将无限时 start 包装成限时成功。
 */
hap_status_t hap_audio_controlled_source_provider_create(
    const hap_audio_source_provider_config_t *config,
    const hap_audio_provider_control_t *control, hap_audio_source_t **out_source);
hap_status_t hap_audio_controlled_sink_provider_create(
    const hap_audio_drainable_sink_config_t *config,
    const hap_audio_provider_control_t *control, hap_audio_sink_t **out_sink);

#ifdef __cplusplus
}
#endif

#endif
