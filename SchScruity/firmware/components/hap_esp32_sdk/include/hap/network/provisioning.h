/*
 * Network Provisioning —— Product API 层：配网状态观察与重配网请求
 *
 * 提供配网状态机查询、事件订阅和非阻塞重配网请求。
 */
#ifndef HAP_NETWORK_PROVISIONING_H
#define HAP_NETWORK_PROVISIONING_H

#include <stdint.h>

#include <hap/error.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_NETWORK_PROVISIONING_EVENT_VERSION UINT32_C(1)
#define HAP_NETWORK_PROVISIONING_OBSERVER_VERSION UINT32_C(1)
#define HAP_NETWORK_PROVISIONING_STATUS_VERSION UINT32_C(1)

typedef struct hap_network_provisioning hap_network_provisioning_t;

typedef uint32_t hap_network_provisioning_state_t;
#define HAP_NETWORK_PROVISIONING_STATE_INACTIVE UINT32_C(1)
#define HAP_NETWORK_PROVISIONING_STATE_CONNECTING UINT32_C(2)
#define HAP_NETWORK_PROVISIONING_STATE_AWAITING_CREDENTIALS UINT32_C(3)
#define HAP_NETWORK_PROVISIONING_STATE_AWAITING_RESPONSE UINT32_C(4)
#define HAP_NETWORK_PROVISIONING_STATE_ONLINE UINT32_C(5)
#define HAP_NETWORK_PROVISIONING_STATE_STOPPING UINT32_C(6)

typedef uint32_t hap_network_provisioning_event_type_t;
#define HAP_NETWORK_PROVISIONING_EVENT_STATE_CHANGED UINT32_C(1)
#define HAP_NETWORK_PROVISIONING_EVENT_SUCCEEDED UINT32_C(2)
#define HAP_NETWORK_PROVISIONING_EVENT_ATTEMPT_FAILED UINT32_C(3)

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_network_provisioning_event_type_t type;
  hap_network_provisioning_state_t state;
  hap_status_t status;
  uint64_t sequence;
} hap_network_provisioning_event_t;

/*
 * Event 只在回调期间有效。回调由配网 SOP 的唯一任务串行执行，不持有内部
 * 锁；回调可以提交 Product Action，但不能调用 provisioning/network 生命周期
 * 接口。
 */
typedef void (*hap_network_provisioning_observer_fn)(
    void *user_data, const hap_network_provisioning_event_t *event);

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_network_provisioning_observer_fn on_event;
  void *user_data;
} hap_network_provisioning_observer_t;

#define HAP_NETWORK_PROVISIONING_OBSERVER_INITIALIZER(on_event_, user_data_) \
  {(uint32_t)sizeof(hap_network_provisioning_observer_t),                    \
   HAP_NETWORK_PROVISIONING_OBSERVER_VERSION, (on_event_), (user_data_)}

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_network_provisioning_state_t state;
  hap_status_t last_status;
  uint64_t sequence;
  uint32_t reprovision_pending;
} hap_network_provisioning_status_t;

#define HAP_NETWORK_PROVISIONING_STATUS_INITIALIZER                          \
  {(uint32_t)sizeof(hap_network_provisioning_status_t),                      \
   HAP_NETWORK_PROVISIONING_STATUS_VERSION,                                  \
   HAP_NETWORK_PROVISIONING_STATE_INACTIVE, HAP_OK, UINT64_C(0),             \
   UINT32_C(0)}

/*
 * 线程安全快照；调用方必须使用
 * HAP_NETWORK_PROVISIONING_STATUS_INITIALIZER。
 */
hap_status_t hap_network_provisioning_get_status(
    const hap_network_provisioning_t *provisioning,
    hap_network_provisioning_status_t *out_status);

/*
 * 普通任务可调用的非阻塞请求，适合由 3 秒长按 Product Action Handler
 * 调用。HAP_OK 表示请求已入队；已排队或已在重新配网返回 ALREADY_EXISTS；
 * 内部状态正忙或命令队列满返回 WOULD_BLOCK。调用不会等待锁、STA 断开、
 * SoftAP/HTTP 启动或新凭据连接。
 * 未联网或正在连接时也可请求；当前有界 STA 尝试结束后执行重配。
 */
hap_status_t hap_network_provisioning_request_reprovision(
    hap_network_provisioning_t *provisioning);

#ifdef __cplusplus
}
#endif

#endif
