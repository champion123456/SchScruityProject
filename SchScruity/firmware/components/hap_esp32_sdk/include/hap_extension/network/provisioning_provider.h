/*
 * Provisioning Provider SPI —— Extension 层：配网后端实现接口
 *
 * 本文件面向实现配网 Provider 的平台/第三方开发者，不面向 Product。
 * 定义凭据结构、Portal Ingress、凭据存储 Ops 和配网 Provider Ops。
 */
#ifndef HAP_EXTENSION_NETWORK_PROVISIONING_PROVIDER_H
#define HAP_EXTENSION_NETWORK_PROVISIONING_PROVIDER_H

#include <stdint.h>

#include <hap/network.h>
#include <hap/network/provisioning.h>
#include <hap_bootstrap/network/provisioning.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_NETWORK_PROVISIONING_CREDENTIAL_VERSION UINT32_C(1)
#define HAP_NETWORK_PROVISIONING_PORTAL_INGRESS_VERSION UINT32_C(1)
#define HAP_NETWORK_PROVISIONING_PROVIDER_OPS_VERSION UINT32_C(2)
#define HAP_NETWORK_PROVISIONING_STORE_OPS_VERSION UINT32_C(2)
#define HAP_NETWORK_PROVISIONING_PROVIDER_CONFIG_VERSION UINT32_C(1)

#define HAP_NETWORK_PROVISIONING_SSID_MAX_BYTES UINT32_C(32)
#define HAP_NETWORK_PROVISIONING_PSK_MAX_BYTES UINT32_C(64)

/*
 * 明文只存在于固定上限值对象中，长度不依赖 NUL。Provider/Store 不得保留
 * 传入指针；需要异步使用时必须在调用内复制，并在离开相应作用域时
 * secure clear。
 */
typedef struct {
  uint32_t size;
  uint32_t version;
  uint32_t ssid_length;
  uint32_t psk_length;
  uint8_t ssid[HAP_NETWORK_PROVISIONING_SSID_MAX_BYTES];
  uint8_t psk[HAP_NETWORK_PROVISIONING_PSK_MAX_BYTES];
} hap_network_provisioning_credential_t;

#define HAP_NETWORK_PROVISIONING_CREDENTIAL_INITIALIZER                      \
  {(uint32_t)sizeof(hap_network_provisioning_credential_t),                  \
   HAP_NETWORK_PROVISIONING_CREDENTIAL_VERSION, UINT32_C(0), UINT32_C(0),    \
   {UINT8_C(0)}, {UINT8_C(0)}}

typedef hap_status_t (*hap_network_provisioning_submit_fn)(
    void *context, const hap_network_provisioning_credential_t *credential);
typedef hap_status_t (*hap_network_provisioning_response_complete_fn)(
    void *context, hap_status_t response_status);

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_network_provisioning_submit_fn submit;
  hap_network_provisioning_response_complete_fn response_complete;
  void *context;
} hap_network_provisioning_portal_ingress_t;

/*
 * portal_start 借用 ingress 到 portal_stop 返回；portal_stop 必须是 HTTP
 * handler callback barrier。submit 返回 HAP_OK 前已持久化覆盖 committed。
 * response_complete 必须在响应发送结束后调用，即使发送失败也必须调用。
 * 响应失败或 STA 失败不撤回已保存凭据。响应未完成时不启动新 STA 尝试。
 *
 * lifecycle、SoftAP/Portal/STA 操作只由 SOP 唯一任务串行调用。
 * sta_connect 必须在有限 timeout 内返回，且不得在返回后继续本次连接。
 * AP/Portal 存在时，sta_connect/sta_disconnect 必须只操作 STA，保留热点与
 * HTTP 服务；连接与 HTTP submit 可并发。softap_stop/destroy 不得断开已
 * 联网的 STA。SOP 在线后才关闭 Portal/AP，再通过 sta_get_status 定时检查。
 * destroy 只销毁当前 AP 或 Portal 实例，Provider Context 的最终释放由
 * provider destroy 完成。
 */
typedef struct {
  uint32_t size;
  uint32_t version;
  hap_status_t (*start)(void *provider_context);
  hap_status_t (*activate)(void *provider_context);
  hap_status_t (*softap_start)(void *provider_context);
  hap_status_t (*portal_start)(
      void *provider_context, uint16_t port,
      const hap_network_provisioning_portal_ingress_t *ingress);
  hap_status_t (*portal_stop)(void *provider_context);
  hap_status_t (*portal_destroy)(void *provider_context);
  hap_status_t (*softap_stop)(void *provider_context);
  hap_status_t (*softap_destroy)(void *provider_context);
  hap_status_t (*sta_connect)(
      void *provider_context,
      const hap_network_provisioning_credential_t *credential,
      uint32_t timeout_ms);
  hap_status_t (*sta_disconnect)(void *provider_context, uint32_t timeout_ms);
  /*
   * 非阻塞只读检查，由 SOP 串行调用；不得改变网络或等待外部连接。
   * HAP_OK + out_online=1 表示链路已连接且具备有效地址；0 表示离线。
   * 查询失败须清零输出并返回错误，SOP 按连接不可用处理。
   */
  hap_status_t (*sta_get_status)(void *provider_context, uint32_t *out_online);
  hap_status_t (*quiesce)(void *provider_context);
  hap_status_t (*stop)(void *provider_context);
  hap_status_t (*destroy)(void *provider_context);
} hap_network_provisioning_provider_ops_t;

/*
 * Store 原子维护 committed/pending 两个槽。stage 不覆盖 committed；submit
 * 在同一受保护事务中 stage + commit，commit 成功即替换 committed，不以
 * 连接验证为条件。rollback 只清理未完成的 pending，绝不恢复旧 committed。
 * load 失败时清零输出。操作须线程安全；SOP 串行化 stage/commit 与 load，
 * 不允许连接结果回写凭据。确定未提交的失败须保留先前 committed；持久化结果
 * 不确定返回 COMMIT_UNKNOWN，后续必须重新从介质读取，不假设旧值仍有效。
 */
typedef struct {
  uint32_t size;
  uint32_t version;
  hap_status_t (*load_committed)(
      void *store_context,
      hap_network_provisioning_credential_t *out_credential);
  hap_status_t (*load_pending)(
      void *store_context,
      hap_network_provisioning_credential_t *out_credential);
  hap_status_t (*stage_pending)(
      void *store_context,
      const hap_network_provisioning_credential_t *credential);
  hap_status_t (*commit_pending)(void *store_context);
  hap_status_t (*rollback_pending)(void *store_context);
} hap_network_provisioning_store_ops_t;

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_network_provisioning_config_t provisioning;
  const hap_network_provisioning_provider_ops_t *provider_ops;
  void *provider_context;
  const hap_network_provisioning_store_ops_t *store_ops;
  void *store_context;
  uint32_t network_subscriber_capacity;
  uint32_t network_event_queue_capacity;
  /* 0 selects the verified Platform default, which must sustain the
   * network callback dispatch chain, never a create-only minimal stack. */
  uint32_t network_callback_task_stack_size_bytes;
} hap_network_provisioning_provider_config_t;

#define HAP_NETWORK_PROVISIONING_PROVIDER_CONFIG_INITIALIZER(                \
    provisioning_, provider_ops_, provider_context_, store_ops_,             \
    store_context_)                                                          \
  {(uint32_t)sizeof(hap_network_provisioning_provider_config_t),             \
   HAP_NETWORK_PROVISIONING_PROVIDER_CONFIG_VERSION, (provisioning_),        \
   (provider_ops_), (provider_context_), (store_ops_), (store_context_),     \
   UINT32_C(0), UINT32_C(0), UINT32_C(0)}

/*
 * 成功后 Network 拥有 provider_context，并在 network destroy 中调用其
 * destroy；store_context 借用到 destroy 返回，由 Provider destroy 负责最终
 * 释放/解除借用。任意失败时两个 Context 所有权均仍属于调用方。
 */
hap_status_t hap_network_provisioning_provider_create(
    const hap_network_provisioning_provider_config_t *config,
    hap_network_provisioning_t **out_provisioning,
    hap_network_t **out_network);

#ifdef __cplusplus
}
#endif

#endif
