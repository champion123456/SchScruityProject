/*
 * BLE Link Bootstrap —— Composition 层：创建与生命周期管理
 *
 * 面向 Composition（组装代码），不面向 Product Behavior。
 * Composition 在这里选择 Provider 实现（HAP 内置平台实现或自定义 Extension实现）、传入配置，
 * 创建出 hap_ble_link_t 并管理其生命周期；Product 拿到的 Facade 与具体 Provider 无关。
 *
 * 生命周期（由 Composition Owner 串行驱动）：
 *
 *   create → register_callbacks → start → （多轮连接/断开）
 *          → stop → 再次 start 或 destroy
 */
#ifndef HAP_BOOTSTRAP_COMMUNICATION_BLE_LINK_H
#define HAP_BOOTSTRAP_COMMUNICATION_BLE_LINK_H

#include <stdint.h>

#include <hap/communication/ble/link.h>
#include <hap/error.h>
#include <hap_extension/communication/ble/link_provider.h>

#ifdef __cplusplus
extern "C" {
#endif

/* hap_ble_link_create_config_t 的结构版本。 */
#define HAP_BLE_LINK_CREATE_CONFIG_VERSION UINT32_C(1)

/* 事件队列默认容量：Provider 上报事件和 Product 回调共用的有界队列。 */
#define HAP_BLE_LINK_DEFAULT_EVENT_QUEUE_CAPACITY UINT32_C(8)
/* 发送队列默认容量：等待 Provider 发出的消息的有界队列。 */
#define HAP_BLE_LINK_DEFAULT_SEND_QUEUE_CAPACITY UINT32_C(8)

typedef struct {
  uint32_t size; /* 结构大小，必须为 sizeof(hap_ble_link_create_config_t)。 */
  uint32_t version; /* 结构版本，必须为 HAP_BLE_LINK_CREATE_CONFIG_VERSION。 */
  const hap_ble_link_provider_ops_t *provider_ops; /* 创建时复制的完整 Provider Ops。 */
  void *provider_context; /* 创建成功后由 Link 拥有的 Provider Context。 */
  uint32_t maximum_message_size_bytes; /* 单个接收或发送消息的最大字节数，必须大于 0。 */
  uint32_t event_queue_capacity; /* Provider 事件与 Product 回调队列容量，必须大于 0。 */
  uint32_t send_queue_capacity; /* 等待 Provider 发送的消息队列容量，必须大于 0。 */
  uint32_t callback_task_stack_size_bytes; /* 0 使用经过验证的平台默认值。 */
} hap_ble_link_create_config_t;

/*
 * 创建配置初始化宏：自动填好 size 和 version，两个队列容量使用上方
 * 默认值，回调执行上下文栈大小填 0（使用平台默认值）。
 */
#define HAP_BLE_LINK_CREATE_CONFIG_INITIALIZER(                              \
    provider_ops_, provider_context_, maximum_message_size_bytes_)           \
  {(uint32_t)sizeof(hap_ble_link_create_config_t),                           \
   HAP_BLE_LINK_CREATE_CONFIG_VERSION, (provider_ops_), (provider_context_), \
   (maximum_message_size_bytes_), HAP_BLE_LINK_DEFAULT_EVENT_QUEUE_CAPACITY, \
   HAP_BLE_LINK_DEFAULT_SEND_QUEUE_CAPACITY, UINT32_C(0)}

/*
 * 创建持续存在的逻辑 Link。
 *
 * maximum_message_size_bytes、event_queue_capacity 和 send_queue_capacity
 * 都必须大于 0。0 不表示使用默认值；调用方应使用
 * HAP_BLE_LINK_CREATE_CONFIG_INITIALIZER 获得默认队列容量。
 *
 * config 和 provider_ops 在返回前被复制。创建成功后 Link 拥有 provider_context，
 * 并在 Destroy 时调用 Provider destroy；创建失败时 provider_context 仍归调用方。
 * 任一容量为 0 或其他配置值无效时返回 HAP_ERROR_INVALID_ARGUMENT。
 */
hap_status_t hap_bootstrap_ble_link_create(
    const hap_ble_link_create_config_t *config, hap_ble_link_t **out_link);

/*
 * 启动 Link 并让 Provider 开始接受连接。
 *
 * 只接受 CREATED 或 STOPPED 状态，在 STARTED 或正在停止时调用返回
 * HAP_ERROR_INVALID_STATE；启动前必须已经成功注册 Product 回调。
 * 成功后 Link 进入 STARTED/DISCONNECTED，等待 Provider 上报通道就绪。
 */
hap_status_t hap_bootstrap_ble_link_start(hap_ble_link_t *link);

/*
 * 停止 Link。
 *
 * 首次调用只接受 STARTED 状态；若前一次 stop() 返回错误并停留在
 * STOPPING，Composition 可以重试。CREATED 或 STOPPED 时调用返回
 * HAP_ERROR_INVALID_STATE。
 *
 * stop() 关闭新的 Product 操作和 Provider Ingress，断开正在使用的
 * 对端，并等待已经开始执行的 Product 回调与 Provider 操作退出。仍在
 * 队列中、尚未开始执行的接收事件和发送消息会被取消并释放，不会进入
 * 下一次 Start。生命周期 Stop 不合成 DISCONNECTED 回调。HAP_OK 返回后
 * Link 为 STOPPED/DISCONNECTED，且没有 Product 或 Provider 回调活跃；
 * 之后可以再次 start。
 */
hap_status_t hap_bootstrap_ble_link_stop(hap_ble_link_t *link);

/*
 * 销毁 CREATED 或 STOPPED Link，并通过 Provider Ops 释放 provider_context。
 * STARTED 或正在停止的 Link 必须先成功 stop。
 */
hap_status_t hap_bootstrap_ble_link_destroy(hap_ble_link_t *link);

#ifdef __cplusplus
}
#endif

#endif
