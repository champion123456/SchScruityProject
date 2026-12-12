/*
 * BLE Link —— Product API 层：单连接双向消息链路
 *
 * 面向 Product Behavior（产品业务代码）。Product 只看到一条持续
 * 存在的逻辑链路：查询是否可用、接收完整消息、发送完整消息、
 * 主动断开。不需要接触 Advertising、GATT、连接句柄或厂商协议栈
 * 类型。本文件把"一条蓝牙连接"抽象成"一条消息管道"。
 *
 * ## 与其他文件的关系
 *
 * - types.h：提供消息载体 hap_ble_byte_span_t（借用式字节区间）。
 * - link_provider.h：链路下半部分的实现契约，Product 永远不包含它。
 * - hap_bootstrap/communication/ble/link.h：创建、启动、停止和销毁
 *   本 Link 对象。
 *
 * 典型用法：Composition 通过 Bootstrap 创建并启动 Link，并注册本
 * 文件定义的回调表；之后 Product 只使用 get_state / send /
 * disconnect 三项操作和两个回调。
 *
 * ## 状态模型
 *
 * Product 只看到两个有效状态：DISCONNECTED ←→ CONNECTED。
 * CONNECTED 的含义比"蓝牙连上了"更严格：要求双向消息通道都通
 * （物理连接建立且对端已订阅本端发送通道）；只连上而未订阅仍是
 * DISCONNECTED。
 *
 * ## 典型使用流程
 *
 *   （Composition 已完成 create + register_callbacks + start）
 *   on_state_changed(CONNECTED, HAP_OK) → 可以开始收发数据
 *   send(link, &msg) == HAP_OK          → 消息已接管，缓冲区可释放
 *   on_message_received(&msg)           → 处理消息（回调内处理完或拷贝）
 *   disconnect(link) == HAP_OK          → 断开请求已接管（异步）
 *   on_state_changed(DISCONNECTED, ...) → 断开完成
 *
 * 注意：send 和 disconnect 返回 HAP_OK 都表示"请求/消息已被接管"，
 * 不代表"对端已收到"或"已断开"；后者以 DISCONNECTED 回调为准。
 * 回调的执行上下文规则见下方"回调执行上下文"注释。
 */
#ifndef HAP_COMMUNICATION_BLE_LINK_H
#define HAP_COMMUNICATION_BLE_LINK_H

#include <stdint.h>

#include <hap/communication/ble/types.h>
#include <hap/error.h>

#ifdef __cplusplus
extern "C" {
#endif

/* hap_ble_link_callbacks_t 的结构版本。 */
#define HAP_BLE_LINK_CALLBACKS_VERSION UINT32_C(1)

/*
 * Link 是持续存在的逻辑端点，不是一次物理连接的 Native Handle。
 * 同一 Link 可以经历多次连接、断开和重新连接，不随对端断开而销毁。
 * Opaque Handle：Product 只持有指针，不访问内部字段。
 */
typedef struct hap_ble_link hap_ble_link_t;

/* Link 的连接状态，取值见下方 HAP_BLE_LINK_STATE_*。 */
typedef uint32_t hap_ble_link_state_t;

#define HAP_BLE_LINK_STATE_INVALID UINT32_C(0)      /* 不是合法 Link 状态。 */
#define HAP_BLE_LINK_STATE_DISCONNECTED UINT32_C(1) /* 双向消息通道未就绪。 */
#define HAP_BLE_LINK_STATE_CONNECTED UINT32_C(2)    /* 双向消息通道已就绪。 */

/*
 * 回调执行上下文（两个回调共用）：
 *
 * 两个回调都在 Framework 拥有的执行上下文中 FIFO 串行执行，不会
 * 并发、不会嵌套，也不运行在厂商协议栈的回调线程上。Product 在
 * 回调中可以调用 get_state / send / disconnect，但不能阻塞，
 * 也不能在回调中再次调用 register_callbacks。
 */

/*
 * Link 状态变化回调。
 *
 * CONNECTED 的 status 必须为 HAP_OK。DISCONNECTED 的 HAP_OK 表示正常断开，
 * 其他值表示 Provider 已经归一化的断开原因。state 和 status 是本次事件的
 * 快照；实时状态可通过 hap_ble_link_get_state() 查询。Composition 主动停止
 * Link 属于生命周期回收，不合成 DISCONNECTED 回调；Stop 返回后查询状态为
 * DISCONNECTED。
 */
typedef void (*hap_ble_link_state_changed_fn)(void *user_data,
                                               hap_ble_link_state_t state,
                                               hap_status_t status);

/*
 * 完整消息接收回调。
 *
 * message 及其 data 只在本次回调期间有效。每次回调只包含一个完整消息，
 * Framework 不拼接相邻消息，也不把一个消息拆成多次 Product 回调。
 */
typedef void (*hap_ble_link_message_received_fn)(
    void *user_data, const hap_ble_byte_span_t *message);

typedef struct {
  uint32_t size;    /* 结构大小，必须为 sizeof(hap_ble_link_callbacks_t)。 */
  uint32_t version; /* 结构版本，必须为 HAP_BLE_LINK_CALLBACKS_VERSION。 */
  hap_ble_link_state_changed_fn on_state_changed; /* Link 状态变化入口。 */
  hap_ble_link_message_received_fn on_message_received; /* 完整消息入口。 */
  void *user_data; /* 两个回调共享的借用上下文，可以为 NULL。 */
} hap_ble_link_callbacks_t;

/* 回调表初始化宏：自动填好 size 和 version，只需传入两个回调和上下文。 */
#define HAP_BLE_LINK_CALLBACKS_INITIALIZER(state_changed_, message_,          \
                                           user_data_)                         \
  {(uint32_t)sizeof(hap_ble_link_callbacks_t),                                \
   HAP_BLE_LINK_CALLBACKS_VERSION, (state_changed_), (message_), (user_data_)}

/*
 * 线程安全地查询 Link 状态。CREATED 和 STOPPED Link 返回 DISCONNECTED。
 * 成功时 out_state 只会是 CONNECTED 或 DISCONNECTED，不会是 INVALID。
 * 本 API 可从 Product 回调调用，但不可从 ISR 调用。
 */
hap_status_t hap_ble_link_get_state(const hap_ble_link_t *link,
                                    hap_ble_link_state_t *out_state);

/*
 * 注册 Link 唯一的 Product 回调接收者。
 *
 * callbacks 及其函数表在返回前被复制；user_data 被借用，跨 Stop/Start 保留，
 * 直到下一次成功注册或 Link Destroy。两个回调都必须非 NULL。只允许由
 * Composition Owner 在 CREATED 或 STOPPED 状态调用，不能从回调中调用。
 * 任一回调为 NULL 或结构体 size/version 不匹配返回
 * HAP_ERROR_INVALID_ARGUMENT；在 STARTED 等其他状态调用返回
 * HAP_ERROR_INVALID_STATE。
 */
hap_status_t hap_ble_link_register_callbacks(
    hap_ble_link_t *link, const hap_ble_link_callbacks_t *callbacks);

/*
 * 提交一个完整的非空消息。
 *
 * HAP_OK 表示消息已经被同步消费或完成深拷贝，返回后调用方可以释放
 * data；不表示对端已经收到。队列满返回 HAP_ERROR_WOULD_BLOCK，Link
 * 未连接或正在断开返回 HAP_ERROR_INVALID_STATE，空消息或消息超过
 * 创建时容量返回 HAP_ERROR_INVALID_ARGUMENT。本 API 可从 Product
 * 回调调用，但不可从 ISR 调用。
 */
hap_status_t hap_ble_link_send(hap_ble_link_t *link,
                               const hap_ble_byte_span_t *message);

/*
 * 请求主动断开正在使用的对端。
 *
 * STARTED/DISCONNECTED 时幂等返回 HAP_OK。已连接时 HAP_OK 只表示 Provider
 * 已接管请求，Product 以之后的 DISCONNECTED 回调作为完成事实。断开请求
 * 接管后拒绝新的 send。CREATED、STOPPED 或正在停止时返回
 * HAP_ERROR_INVALID_STATE。本 API 可从 Product 回调调用，但不可从 ISR 调用。
 */
hap_status_t hap_ble_link_disconnect(hap_ble_link_t *link);

#ifdef __cplusplus
}
#endif

#endif
