/*
 * ESP32 ESP-SR AFE —— 平台 Bootstrap 层：声学前端降噪装饰器
 *
 * 基于 ESP-SR AFE 的 AudioSource 装饰器，对采集 PCM 进行单麦降噪。
 */
#ifndef HAP_ESP32_BOOTSTRAP_AUDIO_ESP_SR_AFE_H
#define HAP_ESP32_BOOTSTRAP_AUDIO_ESP_SR_AFE_H

#include <stdint.h>

#include <hap/audio.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_ESP32_ESP_SR_AFE_CONFIG_VERSION UINT32_C(1)

typedef struct hap_esp32_esp_sr_afe hap_esp32_esp_sr_afe_t;

/*
 * ESP-SR AFE 声学前端，作为 AudioSource 装饰器接入采集链路：Composition 把
 * 平台采集 Source 交给它，得到一个新的 AudioSource，pull 返回的 PCM 已经过
 * AFE 降噪。装饰后的 Source 与被装饰 Source 遵循同一份公共 Audio 契约，
 * VoiceSession 与 KWS 无需感知它的存在。
 *
 * inner 为借用关系：装饰器只在 start/pull/stop 中转发调用，不接管销毁；
 * Composition 必须保证 inner 生命周期长于装饰器，并按创建的逆序销毁。
 *
 * 阶段约束：本前端只做单麦（input_format "M"）降噪，不做 AEC——AEC 需要
 * 同步回采参考通道；有此输入时可另选 esp_sr_aec.h 的独立 AEC 装饰器。
 */
typedef struct {
  uint32_t size;
  uint32_t version;
  /* 被装饰的采集 Source，必须输出 16 kHz 单声道 S16_LE。 */
  hap_audio_source_t *inner;
} hap_esp32_esp_sr_afe_config_t;

#define HAP_ESP32_ESP_SR_AFE_CONFIG_INITIALIZER                               \
  {(uint32_t)sizeof(hap_esp32_esp_sr_afe_config_t),                          \
   HAP_ESP32_ESP_SR_AFE_CONFIG_VERSION, NULL}

/*
 * 创建 AFE 前端并返回装饰后的 AudioSource。out_source 归调用方所有，销毁
 * 顺序：先 hap_audio_source_destroy(out_source)，再本前端 destroy，最后才能
 * 销毁 inner。
 */
hap_status_t hap_esp32_bootstrap_esp_sr_afe_create(
    const hap_esp32_esp_sr_afe_config_t *config,
    hap_esp32_esp_sr_afe_t **out_afe, hap_audio_source_t **out_source);

/* 释放 AFE 实例；要求装饰后的 Source 已经销毁。 */
hap_status_t hap_esp32_bootstrap_esp_sr_afe_destroy(
    hap_esp32_esp_sr_afe_t *afe);

#ifdef __cplusplus
}
#endif

#endif
