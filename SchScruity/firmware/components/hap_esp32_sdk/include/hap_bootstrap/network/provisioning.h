/*
 * Network Provisioning Bootstrap —— Composition 层：配网配置与创建
 *
 * 定义配网对象的配置结构（命令队列、STA 超时、Observer）。
 */
#ifndef HAP_BOOTSTRAP_NETWORK_PROVISIONING_H
#define HAP_BOOTSTRAP_NETWORK_PROVISIONING_H

#include <stdint.h>

#include <hap/network/provisioning.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_NETWORK_PROVISIONING_CONFIG_VERSION UINT32_C(1)
#define HAP_NETWORK_PROVISIONING_HTTP_PORT UINT16_C(7890)
#define HAP_NETWORK_PROVISIONING_REPROVISION_PRESS_MS UINT32_C(3000)
#define HAP_NETWORK_PROVISIONING_DEFAULT_COMMAND_QUEUE_CAPACITY UINT32_C(8)

/* 每次失败结束后固定等待五秒；在线检查使用同一周期。 */
#define HAP_NETWORK_PROVISIONING_STATION_RETRY_DELAY_MS UINT32_C(5000)
#define HAP_NETWORK_PROVISIONING_LINK_CHECK_INTERVAL_MS UINT32_C(5000)

typedef struct {
  uint32_t size;
  uint32_t version;
  uint32_t command_queue_capacity;
  /*
   * SOP 任务栈字节数。0 表示使用 Platform 验证默认：Platform 实现必须保证该
   * 默认承载得起 Portal/STA 状态机与配网事件处理调用链，不得回退到仅够
   * 创建任务的最小栈（HAP 自带的 POSIX 与 ESP32 OSAL 均满足）。Product
   * 按真机高水位显式配置并保留安全余量仍是首选。
   */
  uint32_t task_stack_size_bytes;
  /* 单次 STA 尝试必须有限；整体 Network connect 可永久等待。 */
  uint32_t station_connect_timeout_ms;
  hap_network_provisioning_observer_t observer;
} hap_network_provisioning_config_t;

#define HAP_NETWORK_PROVISIONING_CONFIG_INITIALIZER(                         \
    station_connect_timeout_ms_, on_event_, user_data_)                      \
  {(uint32_t)sizeof(hap_network_provisioning_config_t),                      \
   HAP_NETWORK_PROVISIONING_CONFIG_VERSION,                                  \
   HAP_NETWORK_PROVISIONING_DEFAULT_COMMAND_QUEUE_CAPACITY, UINT32_C(0),     \
   (station_connect_timeout_ms_),                                             \
   HAP_NETWORK_PROVISIONING_OBSERVER_INITIALIZER((on_event_), (user_data_))}

/*
 * 配网对象作为一个 hap_network_t backend 运行。Composition 只对返回的
 * 稳定 Network handle 执行 start/connect/disconnect/quiesce/stop/destroy；
 * backend start 创建 SOP 任务，quiesce/stop 形成 Portal ingress 与 observer
 * 回调屏障。
 */

#ifdef __cplusplus
}
#endif

#endif
