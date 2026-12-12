/*
 * KWS Provider SPI —— Extension 层：唤醒检测后端实现接口
 *
 * 面向实现 KWS Provider 的平台/第三方开发者，不面向 Product。
 * 定义唤醒事件结构、Provider Ops 和唤醒报告入口。
 */
#ifndef HAP_EXTENSION_KWS_PROVIDER_H
#define HAP_EXTENSION_KWS_PROVIDER_H

#include <stdint.h>

#include <hap/audio.h>
#include <hap/error.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_KWS_PROVIDER_OPS_VERSION UINT32_C(1)
#define HAP_KWS_WAKE_EVENT_VERSION UINT32_C(1)

typedef struct {
  uint32_t size;
  uint32_t version;
  const char *wake_word_id;
  /* 检测发生的本地单调时间，单位 us；0 合法。
   * 无法确定检测时间时使用 HAP_AUDIO_TIMESTAMP_UNKNOWN_US。 */
  uint64_t occurred_at_us;
  uint32_t confidence_percent;
} hap_kws_wake_event_t;

#define HAP_KWS_WAKE_EVENT_INITIALIZER                                        \
  {(uint32_t)sizeof(hap_kws_wake_event_t), HAP_KWS_WAKE_EVENT_VERSION, NULL,  \
   HAP_AUDIO_TIMESTAMP_UNKNOWN_US, UINT32_C(0)}

/*
 * Provider 的唤醒事件入口。Provider 必须从普通任务调用，禁止从 ISR 调用。
 * event 及其中的字符串只在本次调用期间被借用。过期的 generation 返回
 * HAP_ERROR_CANCELLED。
 */
typedef hap_status_t (*hap_kws_wake_ingress_fn)(
    void *ingress_context, uint64_t generation,
    const hap_kws_wake_event_t *event);

/*
 * start 同时接收 generation 和该轮唯一合法的唤醒事件入口。
 * stop 是 Provider 回调屏障。feed 不可重入；frame 及其 PCM 数据只在调用期间
 * 被借用。destroy 负责释放 provider_context。
 */
typedef struct {
  uint32_t size;
  uint32_t version;
  /* 启动指定 generation，并保存该轮唯一合法的唤醒事件入口。 */
  hap_status_t (*start)(void *provider_context, uint64_t generation,
                        hap_kws_wake_ingress_fn wake_ingress,
                        void *wake_ingress_context);
  /* 对一帧借用的 PCM 音频执行不可重入的唤醒检测。 */
  hap_status_t (*feed)(void *provider_context,
                       const hap_audio_frame_t *frame);
  /* 停止检测并等待该 generation 的 Provider 回调全部退出。 */
  hap_status_t (*stop)(void *provider_context);
  /* 释放 Provider Context 及其持有的实现资源。 */
  hap_status_t (*destroy)(void *provider_context);
} hap_kws_provider_ops_t;

#define HAP_KWS_PROVIDER_OPS_INITIALIZER(start_, feed_, stop_, destroy_)       \
  {(uint32_t)sizeof(hap_kws_provider_ops_t), HAP_KWS_PROVIDER_OPS_VERSION,     \
   (start_), (feed_), (stop_), (destroy_)}

/* 通用同步 Detector：一个 Provider 定义一个检测条件，词/模型由其创建者配置。
 * Framework 只消费是否命中，不要求内置词 ID、厂商模型名或自定义字符串。 */
#define HAP_KWS_DETECTION_VERSION UINT32_C(1)
typedef struct {
  uint32_t size;
  uint32_t version;
  uint32_t matched; /* 仅接受 0（未命中）或 1（命中）。 */
  uint64_t occurred_at_us;
} hap_kws_detection_t;
#define HAP_KWS_DETECTION_INITIALIZER \
  {(uint32_t)sizeof(hap_kws_detection_t), HAP_KWS_DETECTION_VERSION, \
   UINT32_C(0), HAP_AUDIO_TIMESTAMP_UNKNOWN_US}

#define HAP_KWS_DETECTOR_OPS_VERSION UINT32_C(1)
typedef struct {
  uint32_t size;
  uint32_t version;
  hap_status_t (*start)(void *context, uint64_t generation, uint32_t timeout_ms);
  hap_status_t (*feed)(void *context, const hap_audio_frame_t *frame,
      hap_kws_detection_t *out_detection, uint32_t timeout_ms);
  hap_status_t (*stop)(void *context, uint32_t timeout_ms);
  hap_status_t (*destroy)(void *context);
} hap_kws_detector_ops_t;
#define HAP_KWS_DETECTOR_OPS_INITIALIZER(start_, feed_, stop_, destroy_) \
  {(uint32_t)sizeof(hap_kws_detector_ops_t), HAP_KWS_DETECTOR_OPS_VERSION, \
   (start_), (feed_), (stop_), (destroy_)}
/*
 * 所有 Ops 必填，由 Detector 串行调用。start 清除上一代处理状态/锁存/PCM；
 * 一次 start 到 stop 为一代，generation 非零且在 Detector 存活期间不复用，
 * 即使换绑 Listener 也不复用。模型、词和阈值在 Provider 创建时配置，start
 * 仅开启检测。Framework 不把自定义检测条件映射为四个内置词中的某个词。
 * feed 的非空 16 kHz mono S16_LE PCM 和 out_detection 仅借用本次调用，
 * 返回后不得读写；异步实现须在返回前自有复制。无命中/失败时 matched=0、
 * occurred_at_us=HAP_AUDIO_TIMESTAMP_UNKNOWN_US；命中时间为本地单调时钟 us，
 * 未知同样用该哨兵，0 合法。返回其他 matched 值为 PROVIDER 错误。输出结构
 * 由 Framework 预置 size/version，Provider 保留头部；正常无命中返回 HAP_OK。
 * timeout_ms 为整个 Ops 调用预算，0 为探测、UINT32_MAX 为无限等待。超时后
 * 保留自有工作/资源；start/feed 任一失败后不再接纳 feed/start，只允许 stop。
 * feed 失败时 Framework 不重送同一帧或采信结果。start 部分失败同样可 stop；
 * stop 成功覆盖所有底层任务、回调、PCM 借用与输出结果屏障，失败保留 Context。
 * stop 对未启动/已停止对象幂等返回 HAP_OK。destroy 只在未启动/stop 成功后
 * 释放 Context，失败保留指针供重试；销毁开始后不得再 start/feed/stop。
 * 禁止在后台继续使用调用方栈内存。
 * 平台自行选择取消、原生异步或安全隔离策略，SPI 不规定 Worker 实现方式。
 */

#ifdef __cplusplus
}
#endif

#endif
