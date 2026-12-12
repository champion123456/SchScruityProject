/*
 * ESP-LCD Raw Touch Provider —— ESP32 Composition 配置契约。
 * 把 Espressif 官方 esp_lcd_touch 组件薄适配成通用 Touch Provider SPI，
 * 只做类型、配置、事件、错误、生命周期和资源所有权的契约转换，
 * 不复制官方组件的核心实现。
 */
#ifndef HAP_ESP32_BOOTSTRAP_INPUT_TOUCH_ESP_LCD_TOUCH_H
#define HAP_ESP32_BOOTSTRAP_INPUT_TOUCH_ESP_LCD_TOUCH_H

#include <stddef.h>
#include <stdint.h>

#include <esp_err.h>
#include <esp_lcd_touch.h>

#include <hap/error.h>
#include <hap_extension/input/touch/provider.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_ESP32_ESP_LCD_TOUCH_TRANSFORM_VERSION UINT32_C(1)
#define HAP_ESP32_ESP_LCD_TOUCH_CONFIG_VERSION UINT32_C(1)

#define HAP_ESP32_ESP_LCD_TOUCH_DEFAULT_POLL_PERIOD_MS UINT32_C(10)        /* 默认轮询周期 */
#define HAP_ESP32_ESP_LCD_TOUCH_DEFAULT_TASK_STACK_SIZE_BYTES UINT32_C(4096)
#define HAP_ESP32_ESP_LCD_TOUCH_DEFAULT_TASK_PRIORITY UINT32_C(5)
#define HAP_ESP32_ESP_LCD_TOUCH_DEFAULT_MAX_TRACKING_DISTANCE_PIXELS       \
  UINT32_C(64)
#define HAP_ESP32_ESP_LCD_TOUCH_DEFAULT_TRACKING_AMBIGUITY_MARGIN_PIXELS   \
  UINT32_C(4)
#define HAP_ESP32_ESP_LCD_TOUCH_TASK_CORE_NO_AFFINITY INT32_C(-1) /* 不绑定核 */

/* Controller 句柄所有权模式，二者互斥，见文件末尾的 create 说明。 */
typedef uint32_t hap_esp32_esp_lcd_touch_ownership_mode_t;
#define HAP_ESP32_ESP_LCD_TOUCH_OWNERSHIP_BORROWED UINT32_C(1) /* 借用外部句柄 */
#define HAP_ESP32_ESP_LCD_TOUCH_OWNERSHIP_FACTORY UINT32_C(2)  /* 工厂回调创建句柄 */

/* 读取模式：轮询或中断唤醒。 */
typedef uint32_t hap_esp32_esp_lcd_touch_read_mode_t;
#define HAP_ESP32_ESP_LCD_TOUCH_READ_MODE_POLLING UINT32_C(1)   /* 周期轮询 */
#define HAP_ESP32_ESP_LCD_TOUCH_READ_MODE_INTERRUPT UINT32_C(2) /* 中断唤醒任务读取 */

/*
 * Factory 模式回调：Provider 每轮 start 调用 factory_create 创建一个
 * Controller 句柄，stop 时调用 factory_destroy 销毁。
 * factory_context 借用至 Provider destroy。
 * factory_create 失败时必须把 out_handle 置 NULL；
 * factory_destroy 负责释放句柄及 create 期间取得的每轮 Board 租约。
 */
typedef esp_err_t (*hap_esp32_esp_lcd_touch_factory_create_fn)(
    void *context, esp_lcd_touch_handle_t *out_handle);
typedef esp_err_t (*hap_esp32_esp_lcd_touch_factory_destroy_fn)(
    void *context, esp_lcd_touch_handle_t handle);

/*
 * 原生坐标到产品逻辑坐标的变换参数。
 * 变换顺序固定：校验原生点边界 -> swap_xy 交换轴 -> 对交换后的各轴做
 * mirror_x/mirror_y 镜像 -> 缩放到逻辑 Surface。
 * 越界的原生点或变换后的点直接拒绝，绝不夹边（clamp）到边界。
 */
typedef struct {
  uint32_t size;
  uint32_t version;
  uint32_t native_width;   /* Controller 原生分辨率宽 */
  uint32_t native_height;  /* Controller 原生分辨率高 */
  uint32_t logical_width;  /* 产品逻辑 Surface 宽 */
  uint32_t logical_height; /* 产品逻辑 Surface 高 */
  uint32_t swap_xy;        /* 非零则交换 X/Y 轴 */
  uint32_t mirror_x;       /* 非零则镜像 X 轴（交换后） */
  uint32_t mirror_y;       /* 非零则镜像 Y 轴（交换后） */
} hap_esp32_esp_lcd_touch_transform_t;

#define HAP_ESP32_ESP_LCD_TOUCH_TRANSFORM_INITIALIZER(                        \
    native_width_, native_height_, logical_width_, logical_height_)           \
  {(uint32_t)sizeof(hap_esp32_esp_lcd_touch_transform_t),                    \
   HAP_ESP32_ESP_LCD_TOUCH_TRANSFORM_VERSION, (native_width_),                \
   (native_height_), (logical_width_), (logical_height_), UINT32_C(0),       \
   UINT32_C(0), UINT32_C(0)}

/*
 * Provider 完整配置。根据 ownership_mode 二选一填充：
 * BORROWED 填 borrowed_handle；FACTORY 填 factory_create/factory_destroy。
 */
typedef struct {
  uint32_t size;
  uint32_t version;
  const char *provider_id; /* create 时拷贝 */
  hap_esp32_esp_lcd_touch_ownership_mode_t ownership_mode;
  esp_lcd_touch_handle_t borrowed_handle; /* BORROWED 模式：借用的句柄 */
  hap_esp32_esp_lcd_touch_factory_create_fn factory_create;  /* FACTORY 模式 */
  hap_esp32_esp_lcd_touch_factory_destroy_fn factory_destroy; /* FACTORY 模式 */
  void *factory_context; /* 借用至 Provider destroy */
  hap_esp32_esp_lcd_touch_read_mode_t read_mode;
  hap_esp32_esp_lcd_touch_transform_t transform;
  uint32_t maximum_contact_count; /* 上报的最大触点数 */
  uint32_t poll_period_ms;        /* 轮询周期，POLLING 模式生效 */
  uint32_t maximum_tracking_distance_pixels; /* 无 Track ID 时单周期最大匹配距离 */
  uint32_t tracking_ambiguity_margin_pixels; /* 候选距离差不超过该值则视为歧义 */
  uint32_t task_stack_size_bytes; /* 读取任务栈大小 */
  uint32_t task_priority;         /* 读取任务优先级 */
  int32_t task_core_affinity;     /* 绑核，-1 表示不绑定 */
} hap_esp32_esp_lcd_touch_config_t;

/* BORROWED 模式初始化宏：默认轮询读取 + 平台默认任务参数。 */
#define HAP_ESP32_ESP_LCD_TOUCH_CONFIG_INITIALIZER(                           \
    provider_id_, borrowed_handle_, transform_, contact_count_)               \
  {(uint32_t)sizeof(hap_esp32_esp_lcd_touch_config_t),                        \
   HAP_ESP32_ESP_LCD_TOUCH_CONFIG_VERSION, (provider_id_),                    \
   HAP_ESP32_ESP_LCD_TOUCH_OWNERSHIP_BORROWED, (borrowed_handle_), NULL,      \
   NULL, NULL, HAP_ESP32_ESP_LCD_TOUCH_READ_MODE_POLLING, (transform_),       \
   (contact_count_), HAP_ESP32_ESP_LCD_TOUCH_DEFAULT_POLL_PERIOD_MS,          \
   HAP_ESP32_ESP_LCD_TOUCH_DEFAULT_MAX_TRACKING_DISTANCE_PIXELS,              \
   HAP_ESP32_ESP_LCD_TOUCH_DEFAULT_TRACKING_AMBIGUITY_MARGIN_PIXELS,          \
   HAP_ESP32_ESP_LCD_TOUCH_DEFAULT_TASK_STACK_SIZE_BYTES,                     \
   HAP_ESP32_ESP_LCD_TOUCH_DEFAULT_TASK_PRIORITY,                             \
   HAP_ESP32_ESP_LCD_TOUCH_TASK_CORE_NO_AFFINITY}

/* FACTORY 模式初始化宏。 */
#define HAP_ESP32_ESP_LCD_TOUCH_FACTORY_CONFIG_INITIALIZER(                   \
    provider_id_, factory_create_, factory_destroy_, factory_context_,        \
    transform_, contact_count_)                                               \
  {(uint32_t)sizeof(hap_esp32_esp_lcd_touch_config_t),                        \
   HAP_ESP32_ESP_LCD_TOUCH_CONFIG_VERSION, (provider_id_),                    \
   HAP_ESP32_ESP_LCD_TOUCH_OWNERSHIP_FACTORY, NULL, (factory_create_),        \
   (factory_destroy_), (factory_context_),                                    \
   HAP_ESP32_ESP_LCD_TOUCH_READ_MODE_POLLING, (transform_),                   \
   (contact_count_), HAP_ESP32_ESP_LCD_TOUCH_DEFAULT_POLL_PERIOD_MS,          \
   HAP_ESP32_ESP_LCD_TOUCH_DEFAULT_MAX_TRACKING_DISTANCE_PIXELS,              \
   HAP_ESP32_ESP_LCD_TOUCH_DEFAULT_TRACKING_AMBIGUITY_MARGIN_PIXELS,          \
   HAP_ESP32_ESP_LCD_TOUCH_DEFAULT_TASK_STACK_SIZE_BYTES,                     \
   HAP_ESP32_ESP_LCD_TOUCH_DEFAULT_TASK_PRIORITY,                             \
   HAP_ESP32_ESP_LCD_TOUCH_TASK_CORE_NO_AFFINITY}

/*
 * 创建 ESP-LCD Touch Provider。所有权模式二选一，且必须严格匹配：
 *
 * - BORROWED：borrowed_handle 非 NULL，两个 factory 回调均为 NULL。
 *   该句柄必须在 Provider destroy 之前持续有效；Composition 只能在
 *   destroy 之后删除它。Provider stop 绝不删除借用的句柄。
 *
 * - FACTORY：borrowed_handle 为 NULL，两个 factory 回调均非 NULL。
 *   Provider 拥有每个返回的句柄，直到对应的 factory_destroy 被调用。
 *
 * 读取模式约束：POLLING 拥有一个轮询任务；INTERRUPT 拥有 Controller
 * 中断回调，但中断只用于唤醒普通任务去读取——产品回调永远不在中断
 * 上下文执行。
 *
 * 排他性：Provider 是其句柄的唯一读者，不能与 esp_lcd_touch_action 或
 * LVGL input device 同时读取同一个 Controller。
 *
 * create 拷贝完整 config 和 provider_id，但借用 factory_context；
 * BORROWED 模式下也借用句柄。create 不访问硬件。
 * 成功后 out_provider 遵循通用 Provider 所有权规则。
 */
hap_status_t hap_esp32_bootstrap_esp_lcd_touch_provider_create(
    const hap_esp32_esp_lcd_touch_config_t *config,
    hap_touch_provider_t **out_provider);

#ifdef __cplusplus
}
#endif

#endif
