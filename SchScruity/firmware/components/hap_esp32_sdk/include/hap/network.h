/*
 * Network —— Product API 层：网络连接状态观察
 *
 * Product 观察网络连接状态的唯一公共接口。
 */
#ifndef HAP_NETWORK_H
#define HAP_NETWORK_H

#include <stdint.h>

#include <hap/error.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_NETWORK_EVENT_VERSION UINT32_C(1)
#define HAP_NETWORK_OBSERVER_VERSION UINT32_C(1)

typedef struct hap_network hap_network_t;

typedef uint32_t hap_network_state_t;
#define HAP_NETWORK_STATE_OFFLINE UINT32_C(1)
#define HAP_NETWORK_STATE_ONLINE UINT32_C(2)

typedef uint64_t hap_network_subscription_t;
#define HAP_NETWORK_SUBSCRIPTION_INVALID UINT64_C(0)

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_network_state_t state;
  hap_status_t status;
  uint64_t sequence;
} hap_network_event_t;

/*
 * 事件只在回调期间有效。同一个 Network 的回调在 Framework 拥有的执行器上
 * FIFO 串行执行，不会内联在生命周期、订阅或 Provider Ingress 调用栈上。
 * 实时 get_state 调用可能观察到比回调事件快照更新的状态。
 */
typedef void (*hap_network_observer_fn)(
    void *user_data, const hap_network_event_t *event);

typedef struct {
  uint32_t size;
  uint32_t version;
  hap_network_observer_fn on_event;
  void *user_data;
} hap_network_observer_t;

/* 普通任务可调用，也可从 observer 回调中调用。Network API 均非 ISR 安全。 */
hap_status_t hap_network_get_state(const hap_network_t *network,
                                   hap_network_state_t *out_state);

/*
 * observer 表在订阅时复制；user_data 借用至取消订阅或 Network 销毁完成。
 * 返回的初始状态与注册原子采样，因此注册之后提交的状态变迁可被本订阅
 * 观察到。订阅变更由 Composition Owner 与 Network 生命周期调用串行执行。
 */
hap_status_t hap_network_subscribe(
    hap_network_t *network, const hap_network_observer_t *observer,
    hap_network_subscription_t *out_subscription,
    hap_network_state_t *out_initial_state);

/*
 * 取消订阅是本订阅的回调屏障：成功后不会再有使用其借用 user_data 的回调
 * 活跃或启动。不得从本订阅自己的回调中调用。
 */
hap_status_t hap_network_unsubscribe(
    hap_network_t *network, hap_network_subscription_t subscription);

#ifdef __cplusplus
}
#endif

#endif
