/*
 * ESP32 Board Descriptor SPI —— 平台 Extension 层：板级硬件描述契约
 *
 * 定义 ESP32 Board Descriptor 的公共结构（GPIO Button 绑定、
 * 板级标识）。Board Descriptor 只描述 HAP 实际消费的硬件资源，
 * 不代表 HAP 独占整块开发板。硬件集成方通过本契约接入任意
 * ESP32 Board。
 */
#ifndef HAP_ESP32_EXTENSION_BOARD_H
#define HAP_ESP32_EXTENSION_BOARD_H

#include <stdint.h>

#include <hap/error.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_ESP32_GPIO_BUTTON_BINDING_VERSION UINT32_C(1)
#define HAP_ESP32_BOARD_DESCRIPTOR_VERSION UINT32_C(1)
/* Board ID 和 Binding ID 的最大字节数，不含末尾 '\0'。 */
#define HAP_ESP32_BOARD_IDENTIFIER_MAX_BYTES UINT32_C(63)

/*
 * ESP32 GPIO Button 的物理绑定。
 *
 * binding_id 是板级资源名，由硬件集成方定义，例如 "button.boot"。
 * Product 使用的语义 button_id 由 Composition 的 Gesture Policy 另行指定，
 * 因此同一块板可以被不同产品复用。
 *
 * Descriptor 只使用普通 C 类型，不暴露 gpio_num_t 或其他 ESP-IDF 类型。
 */
typedef struct {
  uint32_t size;
  uint32_t version;
  const char *binding_id;
  int32_t gpio_num;
  uint32_t active_level;
  uint32_t disable_internal_pull; /* 1=使用板载外部偏置，不启用内部上下拉 */
  uint32_t can_wake_device; /* 1=该 Target 和接线已确认支持 Button 省电唤醒 */
} hap_esp32_gpio_button_binding_t;

#define HAP_ESP32_GPIO_BUTTON_BINDING_INITIALIZER_EX(                        \
    binding_id_, gpio_num_, active_level_, disable_internal_pull_,           \
    can_wake_device_)                                                        \
  {(uint32_t)sizeof(hap_esp32_gpio_button_binding_t),                        \
   HAP_ESP32_GPIO_BUTTON_BINDING_VERSION, (binding_id_), (gpio_num_),        \
   (active_level_), (disable_internal_pull_), (can_wake_device_)}

/* 常用安全默认值：启用匹配 active_level 的内部上下拉，不启用省电唤醒。 */
#define HAP_ESP32_GPIO_BUTTON_BINDING_INITIALIZER(                           \
    binding_id_, gpio_num_, active_level_)                                  \
  HAP_ESP32_GPIO_BUTTON_BINDING_INITIALIZER_EX(                              \
      (binding_id_), (gpio_num_), (active_level_), UINT32_C(0), UINT32_C(0))

/*
 * 一个固件所选择板子的 ESP32 资源描述。
 *
 * Descriptor 及其数组由产品/硬件集成源码静态持有。Framework 和 Platform
 * 不接管这些内存。gpio_button_count 为 0 时 gpio_buttons 必须为 NULL。
 */
typedef struct {
  uint32_t size;
  uint32_t version;
  const char *board_id;
  const hap_esp32_gpio_button_binding_t *gpio_buttons;
  uint32_t gpio_button_count;
} hap_esp32_board_descriptor_t;

#define HAP_ESP32_BOARD_DESCRIPTOR_INITIALIZER(                             \
    board_id_, gpio_buttons_, gpio_button_count_)                           \
  {(uint32_t)sizeof(hap_esp32_board_descriptor_t),                          \
   HAP_ESP32_BOARD_DESCRIPTOR_VERSION, (board_id_), (gpio_buttons_),        \
   (gpio_button_count_)}

/*
 * 使用当前 ESP32 Target 校验 Descriptor。重复 binding_id 或 GPIO 返回
 * HAP_ERROR_ALREADY_EXISTS；无效标识符、GPIO、布尔字段或布局返回
 * HAP_ERROR_INVALID_ARGUMENT；未知版本返回 HAP_ERROR_UNSUPPORTED。
 */
hap_status_t hap_esp32_board_validate(
    const hap_esp32_board_descriptor_t *descriptor);

/*
 * 返回 Descriptor 内借用的 Button Binding。调用方不得释放或修改它；
 * Descriptor 生命周期必须覆盖返回指针的使用期。
 */
hap_status_t hap_esp32_board_find_gpio_button(
    const hap_esp32_board_descriptor_t *descriptor, const char *binding_id,
    const hap_esp32_gpio_button_binding_t **out_binding);

#ifdef __cplusplus
}
#endif

#endif
