/*
 * ESP32 Bailian Qwen MMI —— 平台 Bootstrap 层：百炼 Qwen 多模态 Agent Backend
 *
 * 基于阿里云百炼 Qwen MMI WebSocket 协议实现 Agent Provider Backend，
 * 支持音频、回复文本、图片问答和命令分发。
 */
#ifndef HAP_ESP32_BOOTSTRAP_PROVIDER_BAILIAN_QWEN_MMI_H
#define HAP_ESP32_BOOTSTRAP_PROVIDER_BAILIAN_QWEN_MMI_H

#include <stdint.h>

#include <hap/command.h>
#include <hap/credential.h>
#include <hap/network.h>
#include <hap/provider.h>
#include <hap/provider_reminder.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_ESP32_BAILIAN_QWEN_MMI_CONFIG_VERSION UINT32_C(5)
#define HAP_ESP32_BAILIAN_QWEN_MMI_IDENTITY_VERSION UINT32_C(1)
#define HAP_ESP32_BAILIAN_QWEN_MMI_PROBE_RESULT_VERSION UINT32_C(1)
#define HAP_ESP32_BAILIAN_QWEN_MMI_LIFECYCLE_RESULT_VERSION UINT32_C(1)
#define HAP_ESP32_BAILIAN_QWEN_MMI_CREDENTIAL_MAX_SIZE UINT32_C(512)

/*
 * 本 SDK 版本的 Provider 初始化栈预算，单位为字节。
 *
 * MIN_BRINGUP_STACK_BYTES：直接调用
 * hap_esp32_bootstrap_bailian_qwen_mmi_create() 的任务在进入 create 时
 * 必须保有的最小剩余栈。产品应使用当前 SDK 的常量配置预算，
 * 并按目标设备的调用路径验证栈水位与安全余量。
 *
 * MANAGED_BRINGUP_STACK_BYTES：create_managed 内部临时 bring-up 任务的
 * 栈大小，由框架配置和管理。
 */
#define HAP_ESP32_BAILIAN_QWEN_MMI_MIN_BRINGUP_STACK_BYTES UINT32_C(12288)
#define HAP_ESP32_BAILIAN_QWEN_MMI_MANAGED_BRINGUP_STACK_BYTES UINT32_C(16384)

typedef struct hap_esp32_bailian_qwen_mmi hap_esp32_bailian_qwen_mmi_t;
/* PTT/TAP also forwards completed input recognition through the optional
 * hap_agent_callbacks_t.on_recognition_text (or VoiceSession's corresponding
 * callback). Independent of agent_text_enabled; partial ASR is not forwarded.
 * A final utterance must fit 6144 UTF-8 bytes; oversized recognition is not
 * truncated or delivered. Recognition does not change voice/audio state.
 * Callback ownership, executor and session fences are defined in hap/provider.h. */
/* Update the active connection's biz_params via vendor UpdateInfo.
 * json/json_bytes is exactly one UTF-8 JSON object (not an outer biz_params
 * wrapper); no terminator required, embedded NUL/trailing non-whitespace is
 * invalid. Supports multiple groups, e.g. user_prompt_params/user_query_params.
 * Values retain their JSON types. Each supplied top-level group replaces that
 * entire group; omitted groups are unchanged. No deep merge, persistent cache
 * or automatic reconnect replay: the owner resubmits current values.
 * Input is borrowed only until return. Requires a started/connected provider;
 * owner serializes updates with session begin/stop/destroy and never calls
 * from a provider callback. No task or connection is created.
 * OK means SDK submission, not cloud acknowledgement. INVALID_ARGUMENT for
 * invalid JSON/input, INVALID_STATE if disconnected, WOULD_BLOCK if occupied
 * (nothing submitted), NO_MEMORY/BUFFER_TOO_SMALL for allocation/representability,
 * PROVIDER if the vendor rejects submission. No fixed payload byte quota. */
hap_status_t hap_esp32_bailian_qwen_mmi_update_biz_params(
    hap_esp32_bailian_qwen_mmi_t *provider, const char *json, uint32_t json_bytes);
/* Global binding matches the vendor singleton. Composition sets before start;
 * set(NULL,NULL) drains an in-flight handler before context can be destroyed.
 * Exact reminder/{set,update,delete}_reminder commands and their bare names are
 * decoded separately from CommandRouter. Limits: 8 items, 8 KiB JSON, IDs 127
 * bytes, content 1023 bytes, 4 picture URLs of <=1023 bytes each. No truncation.
 * Execution result is returned using command_request_id. Missing handler fails. */
hap_status_t hap_esp32_bailian_qwen_mmi_set_reminder_handler(hap_reminder_handler_fn handler, void *context);

/* PTT Bundle also attaches Video Port (hap/provider_video.h), feature
 * agent-bailian-video. CONNECT/EXIT use RequestToRespond video controls;
 * frames use UpdateInfo images, never a separate question per frame.
 * Image send capacity grows with the escaped message, preferring PSRAM with
 * ordinary byte-addressable memory fallback; Product owns
 * resolution/compression/upload budgets. Allocation/length overflow fails,
 * never truncates. At most 2 accepted frames/second; faster or SDK-busy submissions
 * return WOULD_BLOCK. No automatic capture, resize, upload or retry queue.
 * Channel state is local acceptance, not server acknowledgement. Wait for
 * CONNECT reply completion before frames; disconnect requires fresh CONNECT.
 * PTT voice sessions can consume the updated visual context. Not OMNI/TAP.
 * A previously accepted frame may still be in flight when EXIT is submitted;
 * stop closes transport. Cloud app configuration and HIL remain required. */

/* PTT Bundle automatically attaches Image Port (hap/provider_image.h).
 * begin_image submits RequestToRespond(prompt, images), without speech input,
 * directly to Bailian's official visual_qa Agent. The cloud application must
 * enable that Agent. Requests require cloud Listening; otherwise WOULD_BLOCK
 * is returned without submission. The existing timeout bounds preparation.
 * TAP Bundles do not attach it. Existing Text send remains unsupported.
 * No fixed JPEG/URL/question byte quota: encoded message capacity is reserved
 * before enqueueing and retained until disconnect. Buffers prefer PSRAM and
 * fall back to ordinary byte-addressable memory if that allocation fails.
 * Product owns resolution/compression/upload budgets. Allocation failure returns
 * NO_MEMORY; unrepresentable vendor lengths return BUFFER_TOO_SMALL; a busy
 * sender may return WOULD_BLOCK. No resize/upload/truncation is performed.
 * URLs must be cloud-accessible. Cloud service limits still apply.
 * agent_text_enabled must be 1 to receive reply text. Response audio still
 * requires a consumer/drain and complete_playback; text-only completion is
 * not implied by receiving text. Product owns response deadline + interrupt.
 * Submission failure retires the round and forces reconnect before reuse. */

/*
 * Development/compile-time provisioning path for Bailian credentials.
 *
 * Both values are exact byte spans without a trailing NUL. The API key must
 * be non-empty, have no embedded NUL and fit the Provider capacity. Only the
 * Beijing (cn-beijing) default Workspace is supported. Its ID must be a DNS
 * label of 1 to 63 ASCII bytes (letters, digits, or hyphens, with no leading
 * or trailing hyphen). Invalid inputs return HAP_ERROR_INVALID_ARGUMENT
 * before the credential pair is written. An NVS-backed ESP32 Credential
 * Store updates the pair with one commit, skipped when both values match.
 *
 * This API deliberately hides the Provider-private Credential IDs from
 * Product code. It is not a production device-activation protocol and does
 * not add encryption-at-rest to the backing NVS partition.
 */
hap_status_t
hap_esp32_bootstrap_bailian_qwen_mmi_provision_development(
    hap_credential_store_t *store, const uint8_t *api_key,
    uint32_t api_key_size, const uint8_t *workspace_id,
    uint32_t workspace_id_size);

/* 中断完成判据。必须显式选择下面的策略；0 和其他值均为非法参数。 */
typedef uint32_t hap_esp32_bailian_qwen_mmi_interrupt_policy_t;
/* 必须收到厂商中断事件才确认成功；播放器停止本身不作为完成证据。 */
#define HAP_ESP32_BAILIAN_QWEN_MMI_INTERRUPT_EVENT_REQUIRED UINT32_C(1)
/*
 * 兼容缺少中断事件的服务：打断期间也允许有效的播放器停止/排空证据确认成功。
 * 调用方仍须持续 pump；一次空读取本身不代表打断已完成。
 */
#define HAP_ESP32_BAILIAN_QWEN_MMI_INTERRUPT_EVENT_OPTIONAL_WITH_PLAYER_STOP \
  UINT32_C(2)

/*
 * 上行/下行编码标识。DEFAULT 映射为 PCM，不根据云端配置自动协商编码。
 * 各方向允许的值见配置字段；枚举存在不代表两个方向都支持。
 */
typedef uint32_t hap_esp32_bailian_qwen_mmi_stream_codec_t;
#define HAP_ESP32_BAILIAN_QWEN_MMI_STREAM_CODEC_DEFAULT UINT32_C(0)
#define HAP_ESP32_BAILIAN_QWEN_MMI_STREAM_CODEC_PCM UINT32_C(1)
#define HAP_ESP32_BAILIAN_QWEN_MMI_STREAM_CODEC_OPUS_RAW UINT32_C(2)
#define HAP_ESP32_BAILIAN_QWEN_MMI_STREAM_CODEC_OPUS_OGG UINT32_C(3)

typedef struct {
  /* 新配置填写 sizeof(hap_esp32_bailian_qwen_mmi_config_t)。 */
  uint32_t size;
  /* 新配置使用 HAP_ESP32_BAILIAN_QWEN_MMI_CONFIG_VERSION，不以 0 取默认。 */
  uint32_t version;
  /* 必填的借用对象，必须存活到 Bundle 销毁；NULL 返回 INVALID_ARGUMENT。 */
  hap_network_t *network;
  hap_credential_store_t *credential_store;
  /* Bailian 应用 ID。必填非空字符串，最多 127 字节（不含 NUL）；创建时复制。 */
  const char *app_id;
  /*
   * 可选的 Bailian 合成音色 ID。NULL 或空字符串会在 Start 请求中省略
   * voice 字段，不回退到二方 SDK 的固定默认音色；非空值原样发送。
   * 不需要云端配音时留空，并在云端关闭 TTS；省略字段本身不会关闭 TTS。
   * 需要或可能需要配音时，接入方须核对云端 TTS 模型与音色的兼容性并验证合成；
   * 留空则由云端决定音色。Framework 不读取或修改云端 TTS 配置。
   */
  const char *voice;
  /*
   * Provider/SDK 上行数据缓冲容量，单位为字节，必须大于 0。
   * 0 返回 HAP_ERROR_INVALID_ARGUMENT，不表示使用默认值或关闭录音。
   */
  uint32_t recorder_buffer_size_bytes;
  /*
   * Provider/SDK 下行数据缓冲容量，单位为字节，必须大于 0；PCM/Opus 均适用。
   * 0 返回 HAP_ERROR_INVALID_ARGUMENT，不表示使用默认值或关闭播放。
   * 本字段不控制 Audio Adapter 的 PCM 播放队列；该队列由所选 Audio Adapter
   * 的 playback_mode/playback_queue_ms 配置。容量应按数据流量和内存预算选取，
   * 创建成功不代表该容量足以应对实际播放抖动。
   */
  uint32_t player_buffer_size_bytes;
  /*
   * 以下三个超时均以毫秒计且必须大于 0；0 返回 HAP_ERROR_INVALID_ARGUMENT，
   * 不表示使用默认值或无限等待。
   */
  /* 连接建立流程中等待 SPEECH_READY 的时限，不是整轮回答的总时限。 */
  uint32_t ready_timeout_ms;
  /* 连接退出/失败清理时，等待传输终态、进行中的操作及回调退出的时限。 */
  uint32_t terminal_timeout_ms;
  /* PTT/TAP 等待打断确认的上限；实际等待还受本次 interrupt 调用超时限制。 */
  uint32_t interrupt_timeout_ms;
  /* 选择上面定义的中断完成判据；没有零值默认策略。 */
  hap_esp32_bailian_qwen_mmi_interrupt_policy_t interrupt_policy;
  /*
   * 必填非空字符串，最多 127 字节（不含 NUL），创建时复制。缺失时云端会接受
   * 连接但永远不进 SPEECH_READY，且不报任何错误，因此 create 对 NULL
   * 或空串直接返回 INVALID_ARGUMENT，不允许静默跳过。
   */
  const char *device_name;
  /* 使用下方 config_use_ptt/tap/duplex 辅助函数选择合法会话模式。 */
  hap_agent_session_mode_t session_mode;
  /*
   * 仅 TAP：从 LLM_COMPLETE 到 TTS_START 的有限等待时长，单位为毫秒。
   * TAP 必须大于 0；PTT/DUPLEX 必须为 0。组合错误返回 INVALID_ARGUMENT。
   * 优先使用下面的 config_use_ptt/tap/duplex 原子设置这两个字段。
   */
  uint32_t no_tts_timeout_ms;
  /*
   * 上行编码：接受 DEFAULT（即 PCM）、PCM、OPUS_RAW。
   * OPUS_OGG 当前返回 HAP_ERROR_UNSUPPORTED；其他值返回 INVALID_ARGUMENT。
   * 编码必须与云端应用匹配；v1 配置没有编码字段，沿用 PCM。
   */
  hap_esp32_bailian_qwen_mmi_stream_codec_t upstream_codec;
  /*
   * 下行编码：创建时接受 DEFAULT（即 PCM）、PCM、OPUS_RAW、OPUS_OGG；
   * 其他值返回 INVALID_ARGUMENT。需与云端实际输出匹配；选择编码不改变
   * player_buffer_size_bytes 必须非零的约束。
   */
  hap_esp32_bailian_qwen_mmi_stream_codec_t downstream_codec;
  /*
   * 每个启用的 Opus 编/解码任务的栈大小，单位为字节；各任务独立分配。
   * 0 或小于 16 KiB 时使用默认 32 KiB，不表示关闭任务；其他值原样使用。
   * 任务栈位于 PSRAM；同时启用编码和解码时需分别预算，不是两者共享一份栈。
   * 产品应按目标设备实测栈水位和内存预算选值；本字段不改变音频缓冲容量。
   */
  uint32_t codec_task_stack_bytes;
  /*
   * Agent Text 下行通道开关，在 CONFIG_VERSION 4 中新增。
   *
   * 置 1 时 Bundle 为 Provider 挂载 Agent Text Port，把百炼返回的回复文本经
   * Framework 的回调 Executor 投递给 Product 的 on_text 消费者（VoiceSession
   * 通过 hap_voice_session_config_t.on_agent_text 透出）。
   * 完整回复最多 6144 UTF-8 字节；显示组件的长度限制由消费者单独处理。
   *
   * 保持 0（v1/v2/v3 旧调用方，或不需要文本的 v4 调用方）时不挂载该 Port，
   * 行为与本字段引入之前完全一致：Agent Text 是可选 Port，挂载它会要求回调表
   * 提供 on_text，因此没有消费者时不应挂载。
   *
   * PTT 下启用后可通过 hap_agent_provider_begin_text 发起文字问答，问题最多
   * 512 UTF-8 字节（不截断）；不启动麦克风，不需要 end_input。回答仍可能包含
   * 音频，调用方必须排空播放并 complete_playback，或超时 interrupt。
   * 普通 send_text 不创建会话，仍返回 HAP_ERROR_UNSUPPORTED。
   */
  uint32_t agent_text_enabled;
  /*
   * 云端 TTS 语速百分比，在 CONFIG_VERSION 5 中新增，创建时复制。
   * 0 使用 100；50..200 原样传递给 Qwen MMI downstream.speech_rate；
   * 其他值返回 HAP_ERROR_INVALID_ARGUMENT，不截断或钳位。
   * 旧版本配置沿用 100。每次重连重新发送创建时的值；要改变语速需重建 Bundle。
   * 不改变本地 PCM 采样率或播放速度。实际合成效果需由所选云端 TTS 模型验证。
   */
  uint32_t speech_rate_percent;
} hap_esp32_bailian_qwen_mmi_config_t;

/*
 * 原子选择 PTT 会话配置：设置 session_mode=PTT_MANUAL_STOP，并把仅 TAP
 * 使用的 no_tts_timeout_ms 固定为 0。除这两个字段外不修改 config。
 */
hap_status_t hap_esp32_bailian_qwen_mmi_config_use_ptt(
    hap_esp32_bailian_qwen_mmi_config_t *config);

/*
 * 原子选择 TAP 会话配置，并设置从 LLM_COMPLETE 到 TTS_START 的有限等待时长。
 * no_tts_timeout_ms 必须大于 0；非法参数返回 HAP_ERROR_INVALID_ARGUMENT，且不修改
 * config。除 session_mode 和 no_tts_timeout_ms 外不修改其他字段。
 */
hap_status_t hap_esp32_bailian_qwen_mmi_config_use_tap(
    hap_esp32_bailian_qwen_mmi_config_t *config,
    uint32_t no_tts_timeout_ms);

/* Select cloud VAD + continuous duplex. Changes only mode and the TAP-only
 * watchdog. Begin once after start; keep sending in every conversation state.
 * Local interrupt closes the transport; the next begin reconnects it. */
hap_status_t hap_esp32_bailian_qwen_mmi_config_use_duplex(
    hap_esp32_bailian_qwen_mmi_config_t *config);

typedef struct {
  uint32_t size;
  uint32_t version;
  const char *backend;
  const char *sdk_version;
  const char *package_revision;
  const char *package_sha256;
  const char *core_library_sha256;
  const char *payg_library_sha256;
  const char *patch_list_sha256;
  const char *pay_mode;
  uint32_t license_enabled;
} hap_esp32_bailian_qwen_mmi_identity_t;

typedef uint32_t hap_esp32_bailian_qwen_mmi_probe_kind_t;
#define HAP_ESP32_BAILIAN_QWEN_MMI_PROBE_TTS UINT32_C(1)
#define HAP_ESP32_BAILIAN_QWEN_MMI_PROBE_QUESTION UINT32_C(2)

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_esp32_bailian_qwen_mmi_probe_kind_t kind;
  uint64_t transport_generation;
  int32_t command_result;
  uint64_t event_mask;
  uint32_t event_count;
  int32_t error_code;
  uint32_t pcm_bytes;
  uint32_t player_reads;
  uint32_t audio_recv_all;
  uint32_t elapsed_ms;
} hap_esp32_bailian_qwen_mmi_probe_result_t;

typedef struct {
  uint32_t size;
  uint32_t version;
  uint64_t network_sequence;
  uint64_t previous_transport_generation;
  uint64_t current_transport_generation;
  uint32_t io_task_active;
  uint32_t supervisor_task_active;
  uint32_t terminal;
} hap_esp32_bailian_qwen_mmi_lifecycle_result_t;

/*
 * 创建并绑定具体 Qwen MMI SDK 与 AgentProvider。返回的 Bundle 拥有 Provider，
 * Provider 拥有 SDK Context；从 Bundle 取得的 AgentProvider 指针为借用关系。
 *
 * 栈预算责任自负：本入口在调用任务上同步创建 Bundle 并检查剩余栈；
 * 剩余栈低于 HAP_ESP32_BAILIAN_QWEN_MMI_MIN_BRINGUP_STACK_BYTES 会返回
 * HAP_ERROR_INVALID_STATE（不创建任何资源）。Product 代码直接调用时必须
 * 用引用该常量的 _Static_assert 固定任务栈预算；无特殊理由请改用下面的
 * create_managed。
 */
hap_status_t hap_esp32_bootstrap_bailian_qwen_mmi_create(
    const hap_esp32_bailian_qwen_mmi_config_t *config,
    hap_esp32_bailian_qwen_mmi_t **out_bundle);
/*
 * 与 create 等价的托管 bring-up 入口（Product 首选）。同步阻塞调用者，
 * 但深调用在框架内部的临时任务（栈
 * HAP_ESP32_BAILIAN_QWEN_MMI_MANAGED_BRINGUP_STACK_BYTES，完成即回收）上
 * 执行，因此调用任务自身的栈大小与 bring-up 不再相关。
 */
hap_status_t hap_esp32_bootstrap_bailian_qwen_mmi_create_managed(
    const hap_esp32_bailian_qwen_mmi_config_t *config,
    hap_esp32_bailian_qwen_mmi_t **out_bundle);
/* 从 Bundle 取得借用的公共 AgentProvider Handle。 */
hap_agent_provider_t *hap_esp32_bailian_qwen_mmi_provider(
    hap_esp32_bailian_qwen_mmi_t *bundle);
/* 查询当前 Bundle 实际链接的 Backend、SDK、包版本和校验信息。 */
hap_status_t hap_esp32_bailian_qwen_mmi_get_identity(
    const hap_esp32_bailian_qwen_mmi_t *bundle,
    hap_esp32_bailian_qwen_mmi_identity_t *out_identity);

/* 通知 Bundle 指定 Network generation 已离线，以触发连接故障处理。 */
hap_status_t hap_esp32_bailian_qwen_mmi_notify_network_offline(
    hap_esp32_bailian_qwen_mmi_t *bundle, uint64_t network_sequence);
/*
 * 在 Provider 空闲时执行一次有界重连，并返回 Transport 生命周期快照。
 * out_result 必须非 NULL；调用前设置 out_result->size = sizeof(*out_result)，
 * out_result->version =
 * HAP_ESP32_BAILIAN_QWEN_MMI_LIFECYCLE_RESULT_VERSION。不满足上述要求时返回
 * HAP_ERROR_INVALID_ARGUMENT。仅 HAP_OK 表示完整快照已取得。
 */
hap_status_t hap_esp32_bailian_qwen_mmi_reconnect_idle(
    hap_esp32_bailian_qwen_mmi_t *bundle, uint32_t timeout_ms,
    hap_esp32_bailian_qwen_mmi_lifecycle_result_t *out_result);
/*
 * 让离线 Bundle 静默并停止 Transport 活动，同时返回生命周期快照。
 * out_result 必须非 NULL；调用前设置 out_result->size = sizeof(*out_result)，
 * out_result->version =
 * HAP_ESP32_BAILIAN_QWEN_MMI_LIFECYCLE_RESULT_VERSION。不满足上述要求时返回
 * HAP_ERROR_INVALID_ARGUMENT。仅 HAP_OK 表示完整快照已取得。
 */
hap_status_t hap_esp32_bailian_qwen_mmi_quiesce_offline(
    hap_esp32_bailian_qwen_mmi_t *bundle, uint32_t timeout_ms,
    hap_esp32_bailian_qwen_mmi_lifecycle_result_t *out_result);
/*
 * 在启动 Bundle 前设置调用方的公网 IP，仅接受 IPv4 地址字面量。
 * 地址复制到 Start.client_info.network.ip，空字符串表示清除。
 * 不自动获取地址或推断位置；网络变化时由调用方更新。
 * 启动后调用返回 INVALID_STATE。
 */
hap_status_t hap_esp32_bailian_qwen_mmi_set_client_ip(
    hap_esp32_bailian_qwen_mmi_t *bundle, const char *ip);

/*
 * 播报固定的 UTF-8 文本，长度为 1..256 字节，不允许内嵌 NUL。
 * 由生命周期所有者在 VoiceSession begin 后、开始推进麦克风采集前立即调用。
 * 最多等待 3 秒，确认同一 Transport 上云端已开始监听，再通过正常的
 * Provider/VoiceSession 事件路径关闭本地输入，以 TRANSCRIPT 提交文本，
 * 不作为模型提示词。仅支持 PTT/TAP。OK 仅表示已提交，不表示播放完成；
 * 调用方须继续推进正常播放器，等待 Sink 排空并完成播放。
 * WOULD_BLOCK 不改变输入状态；其他失败需要停止并恢复。
 * 禁止在回调中调用，也不得与生命周期或音频方法并发调用。
 */
hap_status_t hap_esp32_bailian_qwen_mmi_speak_text(
    hap_esp32_bailian_qwen_mmi_t *bundle, const char *text, uint32_t bytes);
/*
 * 由同一 Bundle 的生命周期所有者完成结果处理器延迟返回的 ticket。
 * 结果文本为 1..512 字节的 UTF-8 文本，在本次调用期间复制或消费。
 * 每轮输入最多有一个待完成的 ticket，有效期为 10 秒；中断、新输入、停止或
 * 重连会使其失效。仅 ON_EXECUTION_RESULT 处理器会收到 ticket。
 * OK 仅表示已提交，不表示已送达；失败后禁止重放，唯有 WOULD_BLOCK 表示
 * 尚未提交、允许重试。须保留当前活动 Session 并继续推进响应处理；
 * 完成 ticket 前不得开始下一轮输入。
 */
hap_status_t hap_esp32_bailian_qwen_mmi_complete_command(
    hap_esp32_bailian_qwen_mmi_t *bundle, uint64_t id,
    hap_status_t status, const char *text);
/*
 * 契约与 complete_command 相同，但文本最多为 256 字节，以原文 TRANSCRIPT
 * 播报，与执行结果在同一请求中提交，不另行发送模型后续请求。
 */
hap_status_t hap_esp32_bailian_qwen_mmi_complete_command_spoken(
    hap_esp32_bailian_qwen_mmi_t *bundle, uint64_t id,
    hap_status_t status, const char *text);

/* 从当前厂商 Player 拉取并推进一批下行音频，返回本次处理的字节数。 */
hap_status_t hap_esp32_bailian_qwen_mmi_pump_player(
    hap_esp32_bailian_qwen_mmi_t *bundle, uint32_t timeout_ms,
    uint32_t *out_pumped_size_bytes);
/* 运行不转发到公共 AudioSink 的 TTS/问答诊断探测，并返回观测结果。 */
hap_status_t hap_esp32_bailian_qwen_mmi_run_silent_probe(
    hap_esp32_bailian_qwen_mmi_t *bundle,
    hap_esp32_bailian_qwen_mmi_probe_kind_t kind, uint32_t timeout_ms,
    hap_esp32_bailian_qwen_mmi_probe_result_t *out_result);
/* 仅供诊断：取得具体 Provider Backend 回调任务的本地 Handle。 */
hap_status_t hap_esp32_bailian_qwen_mmi_get_callback_task_handle(
    hap_esp32_bailian_qwen_mmi_t *bundle, uint32_t timeout_ms,
    void **out_native_task_handle);
/* 仅供诊断：取得 Framework 公共回调 Executor 对应任务的本地 Handle。 */
hap_status_t
hap_esp32_bailian_qwen_mmi_get_framework_callback_task_handle(
    hap_esp32_bailian_qwen_mmi_t *bundle, void **out_native_task_handle);
/* 在公共 Provider 已停止后销毁 Bundle、Provider 和 SDK Context。 */
hap_status_t hap_esp32_bootstrap_bailian_qwen_mmi_destroy(
    hap_esp32_bailian_qwen_mmi_t *bundle);

/*
 * 命令路由接口。
 *
 * 厂商 SDK 只暴露一张进程级命令回调表，因此该绑定刻意设计为单例。Composition
 * 必须在启动 Provider 回调源前挂接 Core Router，并且只有在 Provider stop 建立
 * 回调屏障后才能清除借用引用。第二个活动 Bailian Bundle 不得替换该绑定。
 * 标准音量指令和厂商透传（bypass）指令都经过产品注册表和安全策略。透传 params
 * 按名称传入 Result Handler：字符串 normValue/value 保留原文；数字、数组和对象
 * 序列化为紧凑 JSON 文本。每个值遵守 HAP_COMMAND_NORMALIZED_VALUE_MAX_BYTES，
 * Router 校验参数名称及类型约束，Product 解释结构化文本的业务模型。
 * ON_EXECUTION_RESULT 将 Handler 结果文本提交给云端。音量增益仍只有一个所有者：
 * hap_audio_sink_set_volume()。
 */
/* 绑定或清除 Composition 持有的全局 CommandRouter 借用引用。 */
void hap_esp32_bailian_qwen_mmi_set_command_router(
    hap_command_router_t *router);

#ifdef __cplusplus
}
#endif

#endif
