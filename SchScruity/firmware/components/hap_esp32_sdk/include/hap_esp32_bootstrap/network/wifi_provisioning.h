/*
 * ESP32 WiFi Provisioning —— 平台 Bootstrap 层：WiFi 配网 Provider
 *
 * 基于 ESP-IDF WiFi SoftAP + HTTP Portal 实现配网 Provider SPI。
 */
#ifndef HAP_ESP32_BOOTSTRAP_NETWORK_WIFI_PROVISIONING_H
#define HAP_ESP32_BOOTSTRAP_NETWORK_WIFI_PROVISIONING_H

#include <stddef.h>
#include <stdint.h>

#include <hap/error.h>
#include <hap/network.h>
#include <hap/media/frame.h>
#include <hap/network/provisioning.h>
#include <hap_bootstrap/network/provisioning.h>
#include <hap_esp32_bootstrap/network/wifi_sta.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_ESP32_WIFI_PROVISIONING_CONFIG_VERSION UINT32_C(3)
#define HAP_ESP32_WIFI_PROVISIONING_HTTP_TASK_STACK_SIZE_BYTES UINT32_C(4096)
#define HAP_ESP32_WIFI_PROVISIONING_NETWORK_SUBSCRIBER_CAPACITY UINT32_C(4)
#define HAP_ESP32_WIFI_PROVISIONING_NETWORK_EVENT_QUEUE_CAPACITY UINT32_C(8)
#define HAP_ESP32_WIFI_PROVISIONING_NETWORK_CALLBACK_STACK_SIZE_BYTES          \
  UINT32_C(4096)
/* Generic Provisioning SOP 任务的验证默认栈：ESP32-S3 上 Portal/STA 状态机与
 * Wi-Fi 事件处理调用链经真机验证的最小充足值。 */
#define HAP_ESP32_WIFI_PROVISIONING_PROVISIONING_TASK_STACK_SIZE_BYTES         \
  UINT32_C(4096)

/*
 * ESP32 SoftAP + HTTP + STA 配网 Adapter 配置。
 *
 * NVS 只在 namespace/key 下保存一个带 size/version 的 Blob；Blob 内部原子维护
 * committed/pending 两个逻辑槽。SoftAP SSID 使用 prefix 加芯片 MAC 后三字节，
 * prefix/password 在 create 内复制。password 为空表示开放热点，否则必须为
 * 8～63 字节。
 * 存储经 HAP NVS Store 完成，保留原 partition/namespace/key 和 Blob 格式。
 * 生命周期内 Adapter 是该命名空间唯一 Owner；外部维护需先停止并销毁它。
 */
typedef struct {
  uint32_t size;
  uint32_t version;
  /* 嵌套 config 中 task_stack_size_bytes 为 0 时，本 Adapter 落到上方验证默认值，
   * 不会把 0 透传给 Framework。 */
  hap_network_provisioning_config_t provisioning;
  const char *nvs_partition;
  const char *nvs_namespace;
  const char *nvs_key;
  const char *softap_ssid_prefix;
  const char *softap_password;
  /* 初始化器默认使用 TEST_WIFI 和空密码；调用方可覆盖为其他初始网络，或将两者
   * 同时设为 NULL，保持无 committed 凭据时进入 Portal 的行为。两个字段必须同时
   * 为 NULL 或同时指向以 NUL 结尾的字符串。启用时 SSID 为 1～32 字节；空密码
   * 表示开放网络，否则为 8～63 字节。create 在返回前深拷贝，调用方仅需保证
   * 字符串在调用期间有效。
   * 初始凭据只在 NVS 没有 committed 凭据时作为内存 fallback，不写入 NVS；
   * pending 未提交时不覆盖它，用户凭据 committed 后始终优先。 */
  const char *initial_station_ssid;
  const char *initial_station_password;
  uint32_t http_task_stack_size_bytes; /* 0 使用 4096 字节。 */
  uint32_t network_subscriber_capacity;
  uint32_t network_event_queue_capacity;
  uint32_t network_callback_task_stack_size_bytes;
  /* 每次启动无线网络后应用，包括 APSTA 模式。MIN_MODEM 保持 ESP-IDF 默认值；
   * 如需最低接收延迟，应显式选择 NONE。 */
  hap_esp32_wifi_power_save_t power_save;
} hap_esp32_wifi_provisioning_config_t;

#define HAP_ESP32_WIFI_PROVISIONING_CONFIG_INITIALIZER(                        \
    station_connect_timeout_ms_, on_event_, user_data_)                        \
  {(uint32_t)sizeof(hap_esp32_wifi_provisioning_config_t),                     \
   HAP_ESP32_WIFI_PROVISIONING_CONFIG_VERSION,                                 \
   HAP_NETWORK_PROVISIONING_CONFIG_INITIALIZER((station_connect_timeout_ms_),  \
                                               (on_event_), (user_data_)),     \
   "nvs",                                                                      \
   "hap_wifi_cfg",                                                             \
   "wifi_config",                                                              \
   "HAP-Device",                                                               \
   "",                                                                         \
   "TEST_WIFI",                                                                \
   "",                                                                         \
   HAP_ESP32_WIFI_PROVISIONING_HTTP_TASK_STACK_SIZE_BYTES,                     \
   HAP_ESP32_WIFI_PROVISIONING_NETWORK_SUBSCRIBER_CAPACITY,                    \
   HAP_ESP32_WIFI_PROVISIONING_NETWORK_EVENT_QUEUE_CAPACITY,                   \
   HAP_ESP32_WIFI_PROVISIONING_NETWORK_CALLBACK_STACK_SIZE_BYTES,              \
   HAP_ESP32_WIFI_POWER_SAVE_MIN_MODEM}

/*
 * config 及其字符串只借用到调用返回；create 成功前已完成所需复制。成功后两个
 * 输出由同一个 Generic Provisioning SOP 拥有；Network destroy 最终调用 Adapter
 * destroy 并清除凭据副本。失败时所有非 NULL 输出均被置为 NULL，工厂释放尚未
 * 转移的 Context。参数、size 或配置形状非法返回 HAP_ERROR_INVALID_ARGUMENT；
 * version 不支持返回 HAP_ERROR_UNSUPPORTED；已有 Wi-Fi Owner 返回
 * HAP_ERROR_ALREADY_EXISTS；分配失败返回 HAP_ERROR_NO_MEMORY；下游创建错误原样
 * 返回。Adapter 独占 esp_wifi；同一固件不得同时创建其他 Wi-Fi Owner。
 */
hap_status_t hap_esp32_bootstrap_wifi_provisioning_create(
    const hap_esp32_wifi_provisioning_config_t *config,
    hap_network_provisioning_t **out_provisioning, hap_network_t **out_network);

/*
 * Composition 可在启动 Network 前使用与 create 相同的配置生成双二维码。
 * 需要 SDK Feature esp32-wifi-provisioning-qr。
 * 仅生成二维码图片，不初始化/占用 Wi-Fi，不要求 Provider 私有句柄。
 * config 仅借用到返回；这里只消费 size/version、softap_ssid_prefix/password。
 * 输出依次为加入本设备热点和打开默认 SoftAP 配网页的 152x152 RGB565 Frame。
 * URL 对应 ESP-IDF 默认 SoftAP IPv4 192.168.4.1 和 HAP Portal 固定端口；
 * 自定义 AP 地址的实现应自行提供对应图片。
 * 成功输出各持有一个引用，调用方最终 hap_media_frame_release；像素优先使用
 * PSRAM，无 PSRAM 空间时使用普通可寻址内存。两次输出参数必须不同。
 * 失败输出均为 NULL，内部回收已生成 Frame。非法字段返回 INVALID_ARGUMENT，
 * 不支持的 config 版本返回 UNSUPPORTED，内存不足返回 NO_MEMORY，MAC 读取
 * 失败返回 IO。普通任务可调用；不缓存、不记录含密码的 Payload。
 */
hap_status_t hap_esp32_bootstrap_wifi_provisioning_create_qr_frames(
    const hap_esp32_wifi_provisioning_config_t *config,
    hap_media_frame_t **out_access, hap_media_frame_t **out_portal);

#ifdef __cplusplus
}
#endif

#endif
