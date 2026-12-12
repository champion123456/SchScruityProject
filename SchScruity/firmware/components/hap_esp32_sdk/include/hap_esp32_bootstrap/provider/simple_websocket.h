/*
 * ESP32 Simple WebSocket Agent —— 平台 Bootstrap 层：简易 WebSocket Agent Backend
 *
 * 基于 ESP-IDF WebSocket 客户端实现 Agent Provider Backend，适用于自定义
 * WebSocket 协议的 Agent 服务。
 */
#ifndef HAP_ESP32_BOOTSTRAP_PROVIDER_SIMPLE_WEBSOCKET_H
#define HAP_ESP32_BOOTSTRAP_PROVIDER_SIMPLE_WEBSOCKET_H

#include <stdint.h>

#include <hap/credential.h>
#include <hap/network.h>
#include <hap/provider.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_ESP32_SIMPLE_WEBSOCKET_AGENT_CONFIG_VERSION UINT32_C(1)

#define HAP_ESP32_SIMPLE_WEBSOCKET_DEFAULT_TEXT_CAPACITY_BYTES UINT32_C(4096)
#define HAP_ESP32_SIMPLE_WEBSOCKET_DEFAULT_AUTH_TOKEN_CAPACITY_BYTES \
  UINT32_C(2048)
#define HAP_ESP32_SIMPLE_WEBSOCKET_DEFAULT_RECONNECT_ATTEMPTS UINT32_C(3)
#define HAP_ESP32_SIMPLE_WEBSOCKET_DEFAULT_RECONNECT_BACKOFF_MS UINT32_C(1000)
#define HAP_ESP32_SIMPLE_WEBSOCKET_DEFAULT_NETWORK_TIMEOUT_MS UINT32_C(10000)
#define HAP_ESP32_SIMPLE_WEBSOCKET_DEFAULT_CALLBACK_QUEUE_CAPACITY UINT32_C(8)
#define HAP_ESP32_SIMPLE_WEBSOCKET_DEFAULT_CONTROL_TASK_STACK_BYTES \
  UINT32_C(3072)

typedef struct {
  uint32_t size;
  uint32_t version;

  /* 借用至 AgentProvider 销毁。AgentProvider start 前 Network 必须已 ONLINE；
   * 本 Adapter 不初始化也不拥有 Wi-Fi。 */
  hap_network_t *network;
  hap_credential_store_t *credential_store;

  /* create 复制 URI。接受 ws:// 和 wss:// 端点。
   * ws:// 为明文，仅适用于受信任的本地网络。 */
  const char *uri;

  /* 凭据在每次 start 时读取，不会被复制进本公开配置。默认发送
   * "Authorization: Bearer <token>"。auth_scheme 可为 NULL 或空串，
   * 此时不带 scheme 直接发送 token。 */
  hap_credential_id_t auth_token_credential_id;
  const char *auth_header_name;
  const char *auth_scheme;

  /* 可选 PEM 或 DER 信任锚，create 时复制，仅 wss:// 使用。
   * wss:// 未提供时使用 ESP-IDF 证书包，主机名验证仍然强制。
   * 指针和大小必须同时提供。ws:// 忽略已提供的信任锚。 */
  const uint8_t *server_certificate;
  uint32_t server_certificate_size_bytes;

  uint32_t max_text_message_size_bytes;
  uint32_t max_auth_token_size_bytes;

  /* 0 禁用重连。正值限制 Network 保持 ONLINE 期间连续失败重连次数。
   * 成功连接重置计数。耗尽后通过 on_event 报告一次连接作用域
   * HAP_AGENT_EVENT_DISCONNECTED（HAP_ERROR_NETWORK）；
   * 恢复策略由 Product/Composition 生命周期 Owner 决定。 */
  uint32_t reconnect_max_attempts;
  uint32_t reconnect_backoff_ms;
  uint32_t network_timeout_ms;

  uint32_t callback_queue_capacity;
  /* Framework Product 回调任务栈（字节）；0 使用 ESP32 Platform 默认值。 */
  uint32_t callback_task_stack_size_bytes;
  uint32_t control_task_stack_size_bytes;
} hap_esp32_simple_websocket_agent_config_t;

#define HAP_ESP32_SIMPLE_WEBSOCKET_AGENT_CONFIG_INITIALIZER(                \
    network_, credential_store_, uri_)                                      \
  {(uint32_t)sizeof(hap_esp32_simple_websocket_agent_config_t),             \
   HAP_ESP32_SIMPLE_WEBSOCKET_AGENT_CONFIG_VERSION, (network_),             \
   (credential_store_), (uri_), HAP_CREDENTIAL_AGENT_TOKEN,                 \
   "Authorization", "Bearer", NULL, UINT32_C(0),                          \
   HAP_ESP32_SIMPLE_WEBSOCKET_DEFAULT_TEXT_CAPACITY_BYTES,                  \
   HAP_ESP32_SIMPLE_WEBSOCKET_DEFAULT_AUTH_TOKEN_CAPACITY_BYTES,            \
   HAP_ESP32_SIMPLE_WEBSOCKET_DEFAULT_RECONNECT_ATTEMPTS,                   \
   HAP_ESP32_SIMPLE_WEBSOCKET_DEFAULT_RECONNECT_BACKOFF_MS,                 \
   HAP_ESP32_SIMPLE_WEBSOCKET_DEFAULT_NETWORK_TIMEOUT_MS,                   \
   HAP_ESP32_SIMPLE_WEBSOCKET_DEFAULT_CALLBACK_QUEUE_CAPACITY, UINT32_C(0), \
   HAP_ESP32_SIMPLE_WEBSOCKET_DEFAULT_CONTROL_TASK_STACK_BYTES}

/*
 * 创建纯文本 Framework AgentProvider，底层使用 Espressif 官方
 * esp_websocket_client 组件。配置字符串/证书字节在 create 时复制；
 * Network 和 Credential Store 为借用，必须比返回的 Provider 活得更久。
 *
 * 选用本 Adapter 的 Product 必须在自己的 idf_component.yml 声明
 *   espressif/esp_websocket_client == 1.7.0
 * HAP 预编译组件不会把该依赖强加给未选用本 Adapter 的产品。
 *
 * 生命周期和回调使用通用 hap_agent_provider_* API。完整 UTF-8 消息
 * 通过 Framework Text Ingress 提交，esp_websocket_client 事件任务不会
 * 直接调用 Product 回调。
 */
hap_status_t hap_esp32_bootstrap_simple_websocket_agent_provider_create(
    const hap_esp32_simple_websocket_agent_config_t *config,
    hap_agent_provider_t **out_provider);

#ifdef __cplusplus
}
#endif

#endif
