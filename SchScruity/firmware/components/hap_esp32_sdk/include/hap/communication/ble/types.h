/*
 * Bluetooth LE —— Product API 与组装接口共享的基础值类型
 *
 * 本文件只定义跨平台的数据表示，不定义 Runtime、Adapter
 * 或具体子能力操作。Product、Composition 和 Provider 三层共用
 * 这些值类型，保证 BLE 数据在层间传递时不需要转换。
 *
 * 本文件所有结构体统一使用 size + version 版本化：调用方必须
 * 把 size 填成 sizeof(该结构体)，version 填成对应的 *_VERSION
 * 宏；这样后续在结构体尾部增加字段时，旧代码和新实现仍能互相
 * 识别，保持二进制兼容。
 */
#ifndef HAP_COMMUNICATION_BLE_TYPES_H
#define HAP_COMMUNICATION_BLE_TYPES_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_BLE_UUID_VERSION UINT32_C(1)     /* hap_ble_uuid_t 的结构版本。 */
#define HAP_BLE_BYTE_SPAN_VERSION UINT32_C(1) /* hap_ble_byte_span_t 的结构版本。 */

/*
 * Generic BLE 使用 Framework 分配的逻辑 ID，不允许 Product 保存或推导
 * Controller、Connection、Advertising Set 或 ATT Native Handle。
 * 非零 ID 在其所属对象的存活期内唯一；对象销毁或连接断开后立即失效。
 */
typedef uint64_t hap_ble_adapter_id_t;
typedef uint64_t hap_ble_advertising_set_id_t;
typedef uint64_t hap_ble_connection_id_t;
typedef uint64_t hap_ble_service_id_t;
typedef uint64_t hap_ble_characteristic_id_t;

#define HAP_BLE_ADAPTER_ID_INVALID UINT64_C(0)
#define HAP_BLE_ADVERTISING_SET_ID_INVALID UINT64_C(0)
#define HAP_BLE_CONNECTION_ID_INVALID UINT64_C(0)
#define HAP_BLE_SERVICE_ID_INVALID UINT64_C(0)
#define HAP_BLE_CHARACTERISTIC_ID_INVALID UINT64_C(0)

/* 根对象 Opaque Handle 的前置声明，供各子能力 Header 共同引用。 */
typedef struct hap_ble_runtime hap_ble_runtime_t;
typedef struct hap_ble_adapter hap_ble_adapter_t;

/* Generic BLE 基础纵切发布的角色；后续角色在尾部扩展。 */
typedef uint32_t hap_ble_role_flags_t;
#define HAP_BLE_ROLE_FLAG_BROADCASTER (UINT32_C(1) << 0)
#define HAP_BLE_ROLE_FLAG_PERIPHERAL (UINT32_C(1) << 1)

/* Product 可见的 PHY；UNKNOWN 表示尚未建立连接或实现没有可用快照。 */
typedef uint32_t hap_ble_phy_t;
#define HAP_BLE_PHY_UNKNOWN UINT32_C(0)
#define HAP_BLE_PHY_1M UINT32_C(1)
#define HAP_BLE_PHY_2M UINT32_C(2)
#define HAP_BLE_PHY_CODED UINT32_C(3)

/*
 * UUID 格式只表示 Product 提供的 UUID 宽度，不表示底层协议栈的 Native UUID
 * 类型。实际广播或 GATT 能否使用某种宽度，由对应 Provider
 * Capabilities 决定。
 */
typedef uint32_t hap_ble_uuid_format_t;

#define HAP_BLE_UUID_FORMAT_INVALID UINT32_C(0) /* 未设置，不是合法 UUID。 */
#define HAP_BLE_UUID_FORMAT_16 UINT32_C(1)      /* Bluetooth 16-bit UUID。 */
#define HAP_BLE_UUID_FORMAT_32 UINT32_C(2)      /* Bluetooth 32-bit UUID。 */
#define HAP_BLE_UUID_FORMAT_128 UINT32_C(3)     /* Bluetooth 128-bit UUID。 */

/* UUID 最多占用 128 bit，即 16 字节。 */
#define HAP_BLE_UUID_MAX_SIZE_BYTES UINT32_C(16)

/*
 * 跨平台 BLE UUID。
 *
 * value 使用规范的大端显示顺序，不使用 Bluetooth 空中包或 NimBLE Native
 * 结构的小端顺序。例如 UUID 12345678-1234-5678-9abc-def012345678 的第一个
 * 字节是 0x12，最后一个字节是 0x78。
 *
 * format 为 16 时只使用 value[0..1]，format 为 32 时只使用 value[0..3]，
 * format 为 128 时使用全部 16 字节。已使用字节按最高有效字节在前排列，
 * 其余字节必须为 0。Platform Adapter 负责转换到协议栈的 Native 表示。
 */
typedef struct {
  uint32_t size;    /* 结构大小，必须为 sizeof(hap_ble_uuid_t)。 */
  uint32_t version; /* 结构版本，必须为 HAP_BLE_UUID_VERSION。 */
  hap_ble_uuid_format_t format; /* UUID 宽度，使用 HAP_BLE_UUID_FORMAT_*。 */
  uint8_t value[HAP_BLE_UUID_MAX_SIZE_BYTES]; /* 规范顺序的 UUID 字节。 */
} hap_ble_uuid_t;

/* 创建一个尚未填写 UUID 值的结构；format == INVALID。 */
#define HAP_BLE_UUID_INITIALIZER                                              \
  {(uint32_t)sizeof(hap_ble_uuid_t), HAP_BLE_UUID_VERSION,                   \
   HAP_BLE_UUID_FORMAT_INVALID, {UINT8_C(0)}}

/*
 * 只读字节区间。
 *
 * data_size_bytes == 0 时 data 必须为 NULL；data_size_bytes > 0 时 data
 * 必须非 NULL。Span 本身不拥有数据，也不延长数据生命周期；具体 API
 * 或事件必须说明数据借用到何时，以及返回成功前是否已经复制或接管数据。
 */
typedef struct {
  uint32_t size;    /* 结构大小，必须为 sizeof(hap_ble_byte_span_t)。 */
  uint32_t version; /* 结构版本，必须为 HAP_BLE_BYTE_SPAN_VERSION。 */
  const uint8_t *data;      /* 借用的首字节地址；空 Span 时为 NULL。 */
  uint32_t data_size_bytes; /* data 指向的有效字节数。 */
} hap_ble_byte_span_t;

/* 创建一个不包含数据的只读 Byte Span。 */
#define HAP_BLE_BYTE_SPAN_INITIALIZER                                        \
  {(uint32_t)sizeof(hap_ble_byte_span_t), HAP_BLE_BYTE_SPAN_VERSION, NULL,   \
   UINT32_C(0)}

#ifdef __cplusplus
}
#endif

#endif
