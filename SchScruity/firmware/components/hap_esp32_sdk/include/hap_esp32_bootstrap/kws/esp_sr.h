/*
 * ESP32 ESP-SR KWS —— 平台 Bootstrap 层：基于 ESP-SR 的唤醒检测 Provider
 *
 * 使用内置四词 WakeNet 实现 KWS Provider SPI。
 */
#ifndef HAP_ESP32_BOOTSTRAP_KWS_ESP_SR_H
#define HAP_ESP32_BOOTSTRAP_KWS_ESP_SR_H

#include <stdint.h>

#include <hap/input/action.h>
#include <hap/kws.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_ESP_SR_KWS_CONFIG_VERSION UINT32_C(1)
#define HAP_ESP_SR_KWS_DEFAULT_MULTINET_DURATION_MS UINT32_C(3000)

typedef uint32_t hap_esp_sr_kws_engine_t;

#define HAP_ESP_SR_KWS_ENGINE_WAKENET UINT32_C(1)
#define HAP_ESP_SR_KWS_ENGINE_MULTINET UINT32_C(2)

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_esp_sr_kws_engine_t engine;
  const char *model_partition_label;
  const char *model_name;
  const char *wake_word_id;
  const char *wake_word_phrase;
  uint32_t threshold_percent;
  uint32_t multinet_duration_ms;
} hap_esp_sr_kws_config_t;

#define HAP_ESP_SR_KWS_CONFIG_INITIALIZER                                     \
  {(uint32_t)sizeof(hap_esp_sr_kws_config_t),                                 \
   HAP_ESP_SR_KWS_CONFIG_VERSION, HAP_ESP_SR_KWS_ENGINE_WAKENET, "srmodels", \
   NULL, NULL, NULL, UINT32_C(0), UINT32_C(0)}

/*
 * 将 ESP-SR Provider 和 Framework KWS Engine 作为一个组合单元创建。返回的
 * Engine 拥有全部平台资源，并借用 Action Ingress。
 * 此回调入口同样仅接受下方四词映射、srmodels 分区及 WAKENET；phrase 必须
 * 为 NULL，threshold/duration 为 0。MultiNet 和其他模型返回 UNSUPPORTED。
 */
/* 按 ESP-SR 模型和唤醒词配置创建可直接注入 VoiceSession 的 KWS Engine。 */
hap_status_t hap_esp32_bootstrap_kws_esp_sr_create(
    const hap_esp_sr_kws_config_t *config,
    hap_input_action_ingress_t *action_ingress,
    hap_kws_engine_t **out_engine);

#define HAP_ESP_SR_WAKE_CONFIG_VERSION UINT32_C(1)
typedef struct {
  uint32_t size;
  uint32_t version;
  hap_kws_wake_word_t wake_word;
} hap_esp_sr_wake_config_t;
#define HAP_ESP_SR_WAKE_CONFIG_INITIALIZER(word_) \
  {(uint32_t)sizeof(hap_esp_sr_wake_config_t), HAP_ESP_SR_WAKE_CONFIG_VERSION, \
   (word_)}
/*
 * 被动创建内置四词 Detector；无自由模型名/路径、短语、MultiNet 或自动选词参数。
 * 其他词由用户自己的 Provider + hap_bootstrap_kws_detector_create 接入 Listener，
 * 不经过本 Factory、四词 CMake 选择器或此处的 srmodels 校验。
 * ESP-SR 2.4.6 / ESP32-S3 固定映射：HI_LEXIN -> wn9_hilexin；
 * XIAOMING_TONGXUE -> wn9_xiaomingtongxue_tts2；
 * HI_MIAOMIAO -> wn9_himiaomiao_tts；
 * XIAOLONG_XIAOLONG -> wn9_xiaolongxiaolong_tts。
 * 构建选择、此配置与 srmodels 分区中的唯一 WakeNet 必须一致。其他 WakeNet、
 * 多 WakeNet、MultiNet、外部模型均拒绝；AFE 处理模型不计为额外唤醒词。
 * 非法 ID=INVALID_ARGUMENT，不支持 Target/合法词=UNSUPPORTED；缺失分区/
 * 模型=NOT_FOUND，内容/选择不匹配=INVALID_ARGUMENT，加载故障=PROVIDER。
 * 模型读取、校验和单个单麦 AFE 在 Listener arm 时执行；失败不得进入 ARMED。
 * 不叠加 ESP-SR AFE Source 装饰器。pause/rearm 复用模型映射并清除检测状态；
 * Listener stop 释放执行资源，Detector destroy 释放模型。out 失败为 NULL。
 */
hap_status_t hap_esp32_bootstrap_kws_esp_sr_wake_create(
    const hap_esp_sr_wake_config_t *config, hap_kws_detector_t **out_detector);

#ifdef __cplusplus
}
#endif

#endif
