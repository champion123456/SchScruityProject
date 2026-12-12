/*
 * ESP-NimBLE BLE Link —— ESP32 Composition 层默认 BLE Link Factory
 *
 * 面向 ESP32-S3/C3 Product Composition，不面向 Product Behavior。
 */
#ifndef HAP_ESP32_BOOTSTRAP_COMMUNICATION_BLE_NIMBLE_LINK_H
#define HAP_ESP32_BOOTSTRAP_COMMUNICATION_BLE_NIMBLE_LINK_H

#include <stdint.h>

#include <hap/communication/ble/types.h>
#include <hap_bootstrap/communication/ble/link.h>

#ifdef __cplusplus
extern "C" {
#endif

/* hap_esp32_nimble_ble_link_config_t 的结构版本。 */
#define HAP_ESP32_NIMBLE_BLE_LINK_CONFIG_VERSION UINT32_C(1)

/*
 * 使用 Legacy Advertising 的 Complete Local Name 最大字节数，不包含
 * C 字符串末尾的 '\0'。设备名放入 Scan Response，Service UUID 放入
 * Advertising Data。
 */
#define HAP_ESP32_NIMBLE_BLE_LINK_MAX_DEVICE_NAME_SIZE_BYTES UINT32_C(29)

/*
 * 默认 Provider 不对一条 Link 消息分片；20 字节可在最小 ATT MTU
 * 23 下作为一次 GATT Write 或 Notification 传输。
 */
#define HAP_ESP32_NIMBLE_BLE_LINK_MAX_MESSAGE_SIZE_BYTES UINT32_C(20)

/* Legacy Advertising 的可配置间隔范围和步长。 */
#define HAP_ESP32_NIMBLE_BLE_LINK_ADVERTISING_INTERVAL_MIN_US UINT32_C(20000)
#define HAP_ESP32_NIMBLE_BLE_LINK_ADVERTISING_INTERVAL_MAX_US UINT32_C(10240000)
#define HAP_ESP32_NIMBLE_BLE_LINK_ADVERTISING_INTERVAL_STEP_US UINT32_C(625)

/* BLE 连接间隔的可配置范围和步长。 */
#define HAP_ESP32_NIMBLE_BLE_LINK_CONNECTION_INTERVAL_MIN_US UINT32_C(7500)
#define HAP_ESP32_NIMBLE_BLE_LINK_CONNECTION_INTERVAL_MAX_US UINT32_C(4000000)
#define HAP_ESP32_NIMBLE_BLE_LINK_CONNECTION_INTERVAL_STEP_US UINT32_C(1250)

/* Peripheral 可以跳过的最大连续连接事件数。 */
#define HAP_ESP32_NIMBLE_BLE_LINK_CONNECTION_LATENCY_MAX UINT32_C(499)

/* 连接监督超时的可配置范围和步长。 */
#define HAP_ESP32_NIMBLE_BLE_LINK_SUPERVISION_TIMEOUT_MIN_MS UINT32_C(100)
#define HAP_ESP32_NIMBLE_BLE_LINK_SUPERVISION_TIMEOUT_MAX_MS UINT32_C(32000)
#define HAP_ESP32_NIMBLE_BLE_LINK_SUPERVISION_TIMEOUT_STEP_MS UINT32_C(10)

/* advertising_tx_power_dbm 使用 ESP-IDF 默认发射功率。 */
#define HAP_ESP32_NIMBLE_BLE_LINK_ADVERTISING_TX_POWER_USE_PLATFORM_DEFAULT INT32_MIN

/*
 * ESP-NimBLE 默认 BLE Link 构造配置。
 *
 * 所有字段由 Product Composition 在调用 Factory 前填写。Factory 在
 * create() 返回前复制整个配置、device_name 字符串和三个 UUID；
 * 返回后调用方可以释放或复用原配置内存。
 */
typedef struct {
  uint32_t size; /* 必须为 sizeof(hap_esp32_nimble_ble_link_config_t)。 */
  uint32_t version; /* 必须为 HAP_ESP32_NIMBLE_BLE_LINK_CONFIG_VERSION。 */
  const char *device_name; /* 非空 UTF-8 设备名，以 '\0' 结尾。 */
  hap_ble_uuid_t service_uuid; /* 广播并注册的 Primary Service UUID。 */
  hap_ble_uuid_t write_characteristic_uuid; /* 对端 Central 向 Product 写入消息的 UUID。 */
  hap_ble_uuid_t notify_characteristic_uuid; /* Product 向对端 Central 发送消息的 UUID。 */
  uint32_t maximum_message_size_bytes; /* 取值 1..HAP_ESP32_NIMBLE_BLE_LINK_MAX_MESSAGE_SIZE_BYTES。 */
  uint32_t advertising_interval_min_us; /* 最小广播间隔；0 表示使用 ESP-NimBLE 默认值。 */
  uint32_t advertising_interval_max_us; /* 最大广播间隔；0 表示使用 ESP-NimBLE 默认值。 */
  uint32_t preferred_connection_interval_min_us; /* 首选最小连接间隔；0 表示使用 ESP-NimBLE 默认值。 */
  uint32_t preferred_connection_interval_max_us; /* 首选最大连接间隔；0 表示使用 ESP-NimBLE 默认值。 */
  uint32_t preferred_connection_latency; /* 首选连接延迟；0 表示使用 ESP-NimBLE 默认值。 */
  uint32_t preferred_supervision_timeout_ms; /* 首选连接监督超时；0 表示使用 ESP-NimBLE 默认值。 */
  int32_t advertising_tx_power_dbm; /* 广播发射功率，或使用上面的平台默认值常量。 */
  uint32_t event_queue_capacity; /* Provider 事件与 Product 回调队列容量，必须大于 0。 */
  uint32_t send_queue_capacity; /* 等待 Provider 发送的消息队列容量，必须大于 0。 */
  uint32_t callback_task_stack_size_bytes; /* 0 使用 ESP32 默认值。 */
} hap_esp32_nimble_ble_link_config_t;

/*
 * 创建默认配置：自动填写 size/version，广播和首选连接参数使用
 * ESP-NimBLE 默认值，广播发射功率使用 ESP-IDF 默认值，两个队列使用
 * BLE Link 默认容量，回调任务栈大小为 0。三个 UUID 按值复制进配置。
 */
#define HAP_ESP32_NIMBLE_BLE_LINK_CONFIG_INITIALIZER(                        \
    device_name_, service_uuid_, write_characteristic_uuid_,                 \
    notify_characteristic_uuid_, maximum_message_size_bytes_)                \
  {(uint32_t)sizeof(hap_esp32_nimble_ble_link_config_t),                     \
   HAP_ESP32_NIMBLE_BLE_LINK_CONFIG_VERSION, (device_name_),                 \
   (service_uuid_), (write_characteristic_uuid_),                            \
   (notify_characteristic_uuid_), (maximum_message_size_bytes_),             \
   UINT32_C(0), UINT32_C(0), UINT32_C(0), UINT32_C(0), UINT32_C(0),          \
   UINT32_C(0),                                                              \
   HAP_ESP32_NIMBLE_BLE_LINK_ADVERTISING_TX_POWER_USE_PLATFORM_DEFAULT,      \
   HAP_BLE_LINK_DEFAULT_EVENT_QUEUE_CAPACITY,                                \
   HAP_BLE_LINK_DEFAULT_SEND_QUEUE_CAPACITY, UINT32_C(0)}

/*
 * 使用 HAP 内置 ESP-NimBLE Provider 创建一个公共 BLE Link。
 *
 * create() 只分配被动对象并复制配置，不初始化 Bluetooth
 * Controller/Host，不开始 Advertising，也不创建物理连接。成功后的
 * Link 处于 CREATED 状态；Composition 必须先注册 Product 回调，再调用
 * hap_bootstrap_ble_link_start()。停止和销毁统一使用
 * hap_bootstrap_ble_link_stop() 和 hap_bootstrap_ble_link_destroy()。
 * start() 会幂等初始化默认 NVS 分区，供 ESP32 Bluetooth PHY 读取和保存
 * RF 校准数据；Provider 不擦除损坏的 NVS，也不在 stop() 时反初始化这个
 * 进程级共享资源。NVS 初始化失败会使 Link 启动失败。
 *
 * config 必须满足：
 * - size/version 与本 Header 匹配；
 * - device_name 是有效的非空 UTF-8 字符串，字节数不超过
 *   HAP_ESP32_NIMBLE_BLE_LINK_MAX_DEVICE_NAME_SIZE_BYTES；
 * - 三个 UUID 都是符合 hap_ble_uuid_t 契约的 16/32/128-bit UUID，
 *   Write 与 Notify Characteristic UUID 不得相同；
 * - maximum_message_size_bytes 为 1..
 *   HAP_ESP32_NIMBLE_BLE_LINK_MAX_MESSAGE_SIZE_BYTES；
 * - 广播间隔的 min/max 必须同时为 0，或同时位于公开范围内、是公开步长的整数倍，
 *   并且 min 不大于 max；
 * - 首选连接间隔的 min/max 必须同时为 0，或同时位于公开范围内、是公开步长的
 *   整数倍，并且 min 不大于 max；
 * - preferred_connection_latency 为 0..499，其中 0 使用 ESP-NimBLE 默认值；
 * - preferred_supervision_timeout_ms 为 0，或位于公开范围内且是公开步长的整数倍；
 * - 首选连接最大间隔和监督超时都非 0 时，监督超时必须严格大于
 *   2 * (1 + connection latency) * maximum connection interval；其余为 0
 *   的首选参数在建立物理连接后沿用该连接的实际值；
 * - advertising_tx_power_dbm 必须为平台默认值常量，或 S3/C3 共同支持的
 *   -24、-21、-18、-15、-12、-9、-6、-3、0、3、6、9、12、15、18、20 dBm；
 * - event_queue_capacity 和 send_queue_capacity 都大于 0。
 *
 * 首选连接参数只代表 Peripheral 向对端提出的期望值。Central 可以选择其他合法
 * 参数，实际连接参数不同不会单独导致 Link 断开或启动失败。
 *
 * Service UUID 与任一 Characteristic UUID 可以相同；GATT 层级和
 * Attribute 类型能够区分它们。Write 与 Notify 位于同一 Service 内，
 * 为保证对端可以根据 UUID 唯一定位收发通道，二者必须不同。
 *
 * out_link 非空时，Factory 在任何后续校验前先将 *out_link 设为 NULL。
 * 成功后 Link 接管 Provider Context 及其拥有的配置副本；任何失败都由
 * Factory 清理尚未转移的资源，调用方不需要执行部分销毁。
 *
 * 同一进程最多存在一个由本 Factory 创建的 Link；第二次创建返回
 * HAP_ERROR_ALREADY_EXISTS。该 Provider 是 Bluetooth Controller 和 NimBLE Host
 * 的唯一 Owner，不得与另一个蓝牙 Owner 在同一 Composition 中并存。
 *
 * 返回值：
 * - HAP_OK：创建成功，*out_link 由 Composition 持有；
 * - HAP_ERROR_INVALID_ARGUMENT：输出指针、结构版本或任一配置值无效；
 * - HAP_ERROR_ALREADY_EXISTS：已存在本 Factory 创建且尚未销毁的 Link；
 * - HAP_ERROR_NO_MEMORY：无法完成 Provider Context、配置副本或 Link 分配。
 */
hap_status_t hap_esp32_bootstrap_nimble_ble_link_create(
    const hap_esp32_nimble_ble_link_config_t *config,
    hap_ble_link_t **out_link);

#ifdef __cplusplus
}
#endif

#endif
