/* Voice Activity Detector SPI —— 平台或产品提供同步人声检测实现。 */
#ifndef HAP_EXTENSION_VOICE_ACTIVITY_DETECTOR_H
#define HAP_EXTENSION_VOICE_ACTIVITY_DETECTOR_H

#include <hap/audio.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_VOICE_ACTIVITY_RESULT_VERSION UINT32_C(1)
typedef struct {
  uint32_t size;
  uint32_t version;
  /* 本次完成的检测块中任一块有人声则为 1，否则为 0。 */
  uint32_t speech_detected;
  /* 已完成检测的单声道采样点数；每个采样点只能报告一次。Provider 可保存不足
   * 原生检测块的自有 PCM；本次可以为 0，也可以包含上次留下的部分采样点。
   * 只报告实际输入的采样点，禁止补零或把计算/网络等待时间算作静音。 */
  uint32_t evaluated_samples;
} hap_voice_activity_result_t;
#define HAP_VOICE_ACTIVITY_RESULT_INITIALIZER   {(uint32_t)sizeof(hap_voice_activity_result_t), HAP_VOICE_ACTIVITY_RESULT_VERSION, 0U, 0U}

#define HAP_VOICE_ACTIVITY_DETECTOR_OPS_VERSION UINT32_C(1)
typedef struct {
  uint32_t size;
  uint32_t version;
  /* 清空原生检测历史与未完成 PCM；每轮输入前调用，失败后仅允许 reset/destroy。 */
  hap_status_t (*reset)(void *context);
  hap_status_t (*process)(void *context, const hap_audio_frame_t *frame,
                         hap_voice_activity_result_t *out_result);
  hap_status_t (*destroy)(void *context);
} hap_voice_activity_detector_ops_t;
#define HAP_VOICE_ACTIVITY_DETECTOR_OPS_INITIALIZER(reset_, process_, destroy_)   {(uint32_t)sizeof(hap_voice_activity_detector_ops_t),    HAP_VOICE_ACTIVITY_DETECTOR_OPS_VERSION, (reset_), (process_), (destroy_)}
/* 全部 Ops 必填且同步，由唯一 Voice owner 串行调用，不能从 ISR 调用。
 * process 接收任意正偶数字节的 16 kHz mono PCM S16_LE；PCM 与输出只借用到返回。
 * 原生块不足时可复制到自有缓冲，不能保存调用者指针或在返回后访问输入/输出。
 * 输出头由 Framework 初始化，Provider 保留头部；无完整块必须返回 0/0。
 * 混合人声/静音的输出按有人声处理，Framework 从下一次纯静音输出起计时；因此
 * 判停可能保守延后最多一个输入帧及原生块的处理边界，不得提前判停。
 * 不持有 Source、采集设备、后台任务或回调；本对象不判断整轮是否结束。
 * 失败不得发布部分结果；后续仅允许 reset/destroy。destroy 失败保留 Context
 * 供重试，开始 destroy 后禁止再次 reset/process。
 */

#ifdef __cplusplus
}
#endif
#endif
