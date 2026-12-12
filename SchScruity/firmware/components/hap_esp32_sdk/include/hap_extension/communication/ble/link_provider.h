/*
 * BLE Link Provider SPI —— Extension 层：完整链路实现接口
 *
 * 面向实现 BLE Link Provider 的平台/第三方开发者，不面向 Product。
 * Product 只使用 hap/communication/ble/link.h 里的 4 个 API，看不到
 * Provider 的存在。
 *
 * ## 定位：Link 的可替换下半部分
 *
 * HAP 把 BLE Link 切成两半：
 *
 *   hap_ble_link_t（Product 看到的 Facade，Framework 持有）
 *           │  调用下面这组函数指针
 *           ▼
 *   Provider 实现（你按本文件的契约自己写）
 *
 * 你实现一个 hap_ble_link_provider_ops_t（一组函数指针）和一个自己
 * 的 context 指针，通过 Bootstrap 的 create 交给 Framework。之后
 * Product 调 send()，Framework 会转调你的 send() 函数指针。
 * Framework 不需要知道你用什么 BLE 协议栈，你也不需要知道
 * Framework 内部结构。
 *
 * ## 两个方向的数据流
 *
 * 方向一：Framework → Provider（命令，靠 ops 函数指针）。
 * Framework 串行调用以下函数，不会同时下发两个正向操作：
 *
 *   start()      开始接受连接，同时收到本轮的 3 个 Ingress 和
 *                generation。
 *   send()       发出一条消息。返回 HAP_OK 前你必须自己消费或拷贝
 *                消息，因为返回后调用方会释放内存。
 *   disconnect() 只接管断开请求；真正断开完成时你要自己通过
 *                disconnected_ingress 上报。
 *   stop()       停止。返回之后你不准再调用本轮任何 Ingress
 *                （这就是"回调屏障"）。
 *   destroy()    释放你自己的 context 资源。
 *
 * 方向二：Provider → Framework（事件上报，靠 Ingress）。
 * Ingress 是 Framework 在 start() 时交给你的 3 个函数指针：
 *
 *   connected_ingress     物理连接已建立且对端已订阅发送通道
 *                         （双向通了）时调用。
 *   message_ingress       收到一条完整消息时调用。数据只借用到本次
 *                         调用返回，Framework 会在返回前深拷贝。
 *   disconnected_ingress  断开时调用。status 必须传归一化的 HAP
 *                         错误码，不能传平台原生 errno。
 *
 * ## generation（轮次号）
 *
 * 每次 start() 生成新的 generation。你上报事件时必须携带本轮收到
 * 的号码。stop() 之后携带过期 generation 的迟到上报会收到
 * HAP_ERROR_CANCELLED 并被丢弃，不会污染下一轮的状态。
 *
 * ## 职责边界
 *
 * Framework 拥有：状态机、有界队列、消息深拷贝、背压（队列满返回
 * WOULD_BLOCK）、generation 校验、回调屏障，以及 provider_context
 * 的生命周期（create 成功后归它管，destroy 时交还你释放）。
 *
 * Provider 拥有：真实的 BLE 资源（Controller、Host、广播、连接、
 * 收发通道），以及把厂商回调翻译成上面 3 个 Ingress 调用。
 *
 * ## 一轮完整流程
 *
 *   Framework: start(generation, 三个 ingress) → 你开始广播、等连接
 *   你:        对端连上并订阅了发送通道        → 调 connected_ingress
 *   你:        收到一条消息                    → 调 message_ingress
 *   Framework: send(msg)                       → 你发出去
 *   你:        对端断开                        → 调 disconnected_ingress
 *   Framework: stop()                          → 你关闭上报入口，此后
 *                                                旧 generation 上报全部被拒
 *   Framework: destroy()                       → 你释放自己的资源
 *
 * 一句话总结：ops 是 Framework 指挥你的遥控器，Ingress 是你向
 * Framework 汇报的对讲机，generation 是对讲机的频道号。
 */
#ifndef HAP_EXTENSION_COMMUNICATION_BLE_LINK_PROVIDER_H
#define HAP_EXTENSION_COMMUNICATION_BLE_LINK_PROVIDER_H

#include <stdint.h>

#include <hap/communication/ble/types.h>
#include <hap/error.h>

#ifdef __cplusplus
extern "C" {
#endif

/* hap_ble_link_provider_ops_t 的结构版本。 */
#define HAP_BLE_LINK_PROVIDER_OPS_VERSION UINT32_C(1)

/*
 * Provider 上报双向消息通道已经就绪。
 *
 * BLE Provider 只有在物理连接建立并且板端发送通道已被对端订阅后
 * 才能调用。generation 必须使用本轮 start() 收到的值。过期
 * generation 返回 HAP_ERROR_CANCELLED；事件队列没有普通事件槽位时
 * 返回 HAP_ERROR_WOULD_BLOCK，此时 Provider 不得把物理连接视为已经被
 * Link 接受。本入口只能从普通任务调用，不能从 ISR 调用。
 */
typedef hap_status_t (*hap_ble_link_provider_connected_ingress_fn)(
    void *ingress_context, uint64_t generation);

/*
 * Provider 上报一个完整的非空消息。
 *
 * message 及其 data 只借用到本次调用返回；Framework 在返回 HAP_OK 前完成
 * 深拷贝。队列满返回 HAP_ERROR_WOULD_BLOCK，过期 generation 返回
 * HAP_ERROR_CANCELLED。本入口只能从普通任务调用，不能从 ISR 调用。
 */
typedef hap_status_t (*hap_ble_link_provider_message_ingress_fn)(
    void *ingress_context, uint64_t generation,
    const hap_ble_byte_span_t *message);

/*
 * Provider 上报双向消息通道已经断开。
 *
 * status 使用 HAP_OK 表示正常断开，其他值必须是已经归一化的 HAP 错误码，
 * 不能传递平台 errno 或厂商错误码。过期 generation 返回
 * HAP_ERROR_CANCELLED。本入口只能从普通任务调用，不能从 ISR 调用。
 */
typedef hap_status_t (*hap_ble_link_provider_disconnected_ingress_fn)(
    void *ingress_context, uint64_t generation, hap_status_t status);

/*
 * 完整 Provider 生命周期与数据操作。
 *
 * start() 开始接受连接，并保存本轮 generation、三个非 NULL Ingress 和借用的
 * ingress_context。Framework 串行调用 start/send/disconnect/stop/destroy，Provider
 * 不会同时收到两个正向操作。send() 返回 HAP_OK 前必须同步消费或深拷贝
 * message；send() 失败只取消该消息，不改变 Link 状态，真实链路失效必须通过
 * disconnected ingress 上报。disconnect() 只接管断开请求，完成时通过
 * disconnected ingress 上报。
 * stop() 停止连接入口并形成 Provider 回调屏障；返回后不得再使用本轮
 * Ingress。若 stop() 返回错误，Framework 可以在同一轮再次调用；一旦返回
 * HAP_OK，Framework 不会在该轮再次调用 Provider stop()。
 * destroy() 释放 provider_context。
 */
typedef struct {
  uint32_t size;    /* 结构大小，必须为 sizeof(hap_ble_link_provider_ops_t)。 */
  uint32_t version; /* 结构版本，必须为 HAP_BLE_LINK_PROVIDER_OPS_VERSION。 */
  hap_status_t (*start)(
      void *provider_context, uint64_t generation,
      hap_ble_link_provider_connected_ingress_fn connected_ingress,
      hap_ble_link_provider_message_ingress_fn message_ingress,
      hap_ble_link_provider_disconnected_ingress_fn disconnected_ingress,
      void *ingress_context); /* 启动一轮链路并保存该轮 Ingress。 */
  hap_status_t (*send)(
      void *provider_context,
      const hap_ble_byte_span_t *message); /* 接管一个完整的发送消息。 */
  hap_status_t (*disconnect)(
      void *provider_context); /* 请求断开正在使用的对端。 */
  hap_status_t (*stop)(
      void *provider_context); /* 停止链路并形成 Provider 回调屏障。 */
  hap_status_t (*destroy)(
      void *provider_context); /* 释放 Provider Context。 */
} hap_ble_link_provider_ops_t;

/* Ops 初始化宏：自动填好 size 和 version，五个函数指针都必须非 NULL。 */
#define HAP_BLE_LINK_PROVIDER_OPS_INITIALIZER(                               \
    start_, send_, disconnect_, stop_, destroy_)                             \
  {(uint32_t)sizeof(hap_ble_link_provider_ops_t),                            \
   HAP_BLE_LINK_PROVIDER_OPS_VERSION, (start_), (send_), (disconnect_),      \
   (stop_), (destroy_)}

#ifdef __cplusplus
}
#endif

#endif
