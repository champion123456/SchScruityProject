/*
 * KWS Engine —— Product API 层：关键词唤醒检测
 */
#ifndef HAP_KWS_H
#define HAP_KWS_H

#include <stdint.h>

#include <hap/audio.h>
#include <hap/error.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct hap_kws_engine hap_kws_engine_t;
typedef struct hap_kws_detector hap_kws_detector_t;

/* HAP 内置唤醒词目录，仅约束内置 Factory，不是通用 Detector 的结果类型。
 * 自定义 Provider 自行配置词和模型；0 及未列出的值不能用于内置选词。 */
typedef uint32_t hap_kws_wake_word_t;
#define HAP_KWS_WAKE_WORD_HI_LEXIN UINT32_C(1)
#define HAP_KWS_WAKE_WORD_XIAOMING_TONGXUE UINT32_C(2)
#define HAP_KWS_WAKE_WORD_HI_MIAOMIAO UINT32_C(3)
#define HAP_KWS_WAKE_WORD_XIAOLONG_XIAOLONG UINT32_C(4)

typedef struct hap_kws_listener hap_kws_listener_t;
typedef uint32_t hap_kws_listener_state_t;
#define HAP_KWS_LISTENER_STOPPED UINT32_C(0)
#define HAP_KWS_LISTENER_PAUSED UINT32_C(1)
#define HAP_KWS_LISTENER_ARMING UINT32_C(2)
#define HAP_KWS_LISTENER_ARMED UINT32_C(3)
#define HAP_KWS_LISTENER_QUIESCING UINT32_C(4)
#define HAP_KWS_LISTENER_DETECTED UINT32_C(5)
#define HAP_KWS_LISTENER_FAILED UINT32_C(6)
#define HAP_KWS_LISTENER_STATUS_VERSION UINT32_C(1)

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_kws_listener_state_t state;
  uint64_t generation;
  uint64_t occurred_at_us;
  /* 输入/检测/收尾的首个错误；正常路径为 HAP_OK。 */
  hap_status_t error;
  /* 可选 Action 通知的错误，不改变已成立的 DETECTED。 */
  hap_status_t notification_error;
} hap_kws_listener_status_t;
#define HAP_KWS_LISTENER_STATUS_INITIALIZER \
  {(uint32_t)sizeof(hap_kws_listener_status_t), \
   HAP_KWS_LISTENER_STATUS_VERSION, HAP_KWS_LISTENER_STOPPED, UINT64_C(0), \
   HAP_AUDIO_TIMESTAMP_UNKNOWN_US, HAP_OK, HAP_OK}

/*
 * Listener 是 Source/Detector 的唯一执行 Owner，独立于 Agent/VoiceSession。
 * arm 为非阻塞接纳：PAUSED/DETECTED -> ARMING -> ARMED；成功接纳分配非零、
 * 对象存活期间不复用的 generation，清除检测锁存、旧 PCM 和未提交的旧通知。
 * 启动失败进入 QUIESCING，屏障完成后 FAILED；DETECTED 仅在 Source/Detector
 * 都停稳后发布，
 * 每轮至多一次。FAILED 必须先通过 Bootstrap stop/start 恢复。
 * ARMING/ARMED/QUIESCING 再次 arm 返回 WOULD_BLOCK，不重置轮次。
 * pause 接纳后进入 QUIESCING，停止后 PAUSED；PAUSED/DETECTED 为幂等成功，
 * FAILED 返回 INVALID_STATE。pause 先取消尚未发布的检测结果；已经发布的
 * DETECTED 保留到下一次 arm。应用在 QUIESCING 时不得开始共享硬件的播放。
 * get_status 是线程安全的值快照，结果保留到下一轮接纳；不转移任何内存。
 * 无检测时间用 HAP_AUDIO_TIMESTAMP_UNKNOWN_US；0 是合法单调时间。
 * 查询前用 STATUS_INITIALIZER 初始化；无效参数/不足 size 返回
 * INVALID_ARGUMENT，未知 version 返回 UNSUPPORTED，不改变 Listener 状态，
 * 查询失败不改输出。arm 接纳时清除两个 error 与检测时间，generation 不复用。
 * STOPPED 下 arm/pause 为 INVALID_STATE。QUIESCING 下 pause 幂等成功，但不
 * 改变故障收尾或 Bootstrap stop 的目标状态，不能借 pause 掩盖输入故障。
 * arm/pause 仅接纳命令，不调用 Provider，不等待 I/O；队列满返回 WOULD_BLOCK，
 * 拒绝时无副作用。Product 在自己的串行上下文消费状态，不从音频线程回调。
 */
hap_status_t hap_kws_listener_arm(hap_kws_listener_t *listener);
hap_status_t hap_kws_listener_pause(hap_kws_listener_t *listener);
hap_status_t hap_kws_listener_get_status(
    hap_kws_listener_t *listener, hap_kws_listener_status_t *out_status);

/*
 * KWS 是高频 Audio Processor。Listener 向 Product 暴露带 generation 的
 * 检测快照和可选 VOICE_WAKE；VoiceSession 路径使用共享 Input Runtime Action。
 *
 * 生命周期调用和 feed() 由 Voice owner task 串行执行。start() 开启新的
 * generation；stop() 拒绝新的 feed 和过期唤醒报告；destroy 仅通过
 * hap_bootstrap/kws/engine.h 提供。
 */
/* 启动 KWS Engine，并开启一轮新的唤醒检测 generation。 */
hap_status_t hap_kws_engine_start(hap_kws_engine_t *engine);

/* 向 KWS Engine 喂入一个非空的 PCM_S16_LE、16000 Hz、单声道音频帧。 */
hap_status_t hap_kws_engine_feed(hap_kws_engine_t *engine,
                                 const hap_audio_frame_t *frame);

/*
 * 停止 KWS Engine。stop() 是 Provider 回调屏障；返回 HAP_OK 后，该 generation
 * 的任何唤醒报告都不能再进入共享 Input Runtime。
 */
hap_status_t hap_kws_engine_stop(hap_kws_engine_t *engine);

#ifdef __cplusplus
}
#endif

#endif
