/*
 * Command Router —— Product API 层：命令授权、校验与分发
 *
 * 与厂商无关的命令路由接口，将归一化命令源送入 Policy 授权、
 * ID 查找、参数校验和 Product Handler 调用。
 */
#ifndef HAP_COMMAND_H
#define HAP_COMMAND_H

#include <stddef.h>
#include <stdint.h>

#include <hap/error.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_COMMAND_VERSION UINT32_C(2)
#define HAP_COMMAND_ROUTER_CONFIG_VERSION UINT32_C(1)
#define HAP_COMMAND_CONSTRAINTS_VERSION UINT32_C(2)
#define HAP_COMMAND_POLICY_VERSION UINT32_C(1)
#define HAP_COMMAND_OUTCOME_VERSION UINT32_C(1)
#define HAP_COMMAND_RESULT_VERSION UINT32_C(2)
#define HAP_COMMAND_ROUTER_STATS_VERSION UINT32_C(1)

/*
 * 表示数值参数缺失的哨兵值。若命令约束允许未设置数值，Handler 将其解释为
 * “使用产品默认值”。
 */
#define HAP_COMMAND_VALUE_UNSET INT32_MIN
#define HAP_COMMAND_PARAMETER_NAME_MAX_BYTES UINT32_C(64)
#define HAP_COMMAND_NORMALIZED_VALUE_MAX_BYTES UINT32_C(4096)

typedef struct hap_command_router hap_command_router_t;

/*
 * 由 Core 持有、与厂商无关的命令描述。该类型刻意不携带 Provider 或安全类型：
 * Provider/Platform 边界的强类型 Adapter 在分发前将厂商事件映射为本类型，使
 * Router 永远不依赖厂商 SDK 或 Provider SPI，保持 Framework 子层边界。
 *
 * command_id、request_token、parameter_name 和 normalized_value 均为借用指针；
 * 调用方必须保证它们在同步 dispatch 返回前持续有效。异步 Product Handler 必须
 * 在返回前深拷贝所需内容。
 *
 * 百炼等字符串协议的 Adapter 始终保留一个规范化字符串。若该字符串还是严格的
 * 十进制 int32，则同时设置 value/has_value，避免既有整数消费者重复解析文本。
 */
typedef struct {
  uint32_t size;
  uint32_t version;
  const char *command_id;
  const char *request_token;
  int32_t value;
  uint32_t has_value; /* 0 表示 value 缺失，即 HAP_COMMAND_VALUE_UNSET */
  uint32_t has_parameter; /* 0 表示命令没有参数；当前最多支持一个参数 */
  const char *parameter_name;
  const char *normalized_value;
  uint32_t normalized_value_bytes; /* 不含结尾 NUL */
} hap_command_t;

typedef enum {
  HAP_COMMAND_PARAMETER_NONE = 0,
  HAP_COMMAND_PARAMETER_INT32 = 1,
  HAP_COMMAND_PARAMETER_TEXT = 2,
} hap_command_parameter_type_t;

/*
 * 命令的云端回复契约。IMMEDIATE 表示云端在下发命令的同时自行回复，端侧不得再
 * 回传执行结果；ON_EXECUTION_RESULT 表示云端等待端侧结果后再生成回复。
 *
 * 该值是产品注册命令时声明的静态契约，必须与云端对应命令的 response_type
 * 保持一致。它属于命令注册元数据，不是下发给 Handler 的业务参数。传输层请求
 * 令牌不能替代此契约：部分 Provider 可能在两种模式下都提供请求令牌。
 */
typedef enum {
  HAP_COMMAND_RESPONSE_IMMEDIATE = 0,
  HAP_COMMAND_RESPONSE_ON_EXECUTION_RESULT = 1,
} hap_command_response_type_t;

/*
 * 注入的安全策略，通常为白名单或默认拒绝。Router 在查找命令前先调用 authorize；
 * 非 OK 状态会拒绝命令，并将该状态作为拒绝原因。NULL Policy 拒绝所有命令。
 * Policy 及其 context 均为借用关系，生命周期必须长于 Router。
 */
typedef struct {
  uint32_t size;
  uint32_t version;
  void *context;
  /* 在命令查找和参数校验前执行授权；返回非 HAP_OK 即拒绝该命令。 */
  hap_status_t (*authorize)(void *context, const hap_command_t *command);
} hap_command_policy_t;

/*
 * 注册时声明、由 Router 强制执行的零或单参数约束。INT32/TEXT 参数要求名称
 * 完全一致；INT32 使用 [value_min, value_max]，TEXT 使用
 * [text_min_bytes, text_max_bytes]。只有 allow_unset 非零时才接受参数缺失。
 * parameter_name 为借用指针，生命周期必须长于注册项。
 */
typedef struct {
  uint32_t size;
  uint32_t version;
  int32_t value_min;
  int32_t value_max;
  uint32_t allow_unset;
  const char *parameter_name;
  hap_command_parameter_type_t parameter_type;
  uint32_t text_min_bytes;
  uint32_t text_max_bytes;
} hap_command_constraints_t;

#define HAP_COMMAND_NO_PARAMETER_INITIALIZER(command_id_, request_token_)     \
  {                                                                           \
    sizeof(hap_command_t), HAP_COMMAND_VERSION, (command_id_),                 \
        (request_token_), HAP_COMMAND_VALUE_UNSET, UINT32_C(0), UINT32_C(0),  \
        NULL, NULL, UINT32_C(0)                                                \
  }

#define HAP_COMMAND_INT32_PARAMETER_INITIALIZER(                              \
    command_id_, request_token_, parameter_name_, normalized_value_,          \
    normalized_value_bytes_, value_)                                          \
  {                                                                           \
    sizeof(hap_command_t), HAP_COMMAND_VERSION, (command_id_),                 \
        (request_token_), (value_), UINT32_C(1), UINT32_C(1),                  \
        (parameter_name_), (normalized_value_), (normalized_value_bytes_)      \
  }

#define HAP_COMMAND_TEXT_PARAMETER_INITIALIZER(                               \
    command_id_, request_token_, parameter_name_, normalized_value_,          \
    normalized_value_bytes_)                                                  \
  {                                                                           \
    sizeof(hap_command_t), HAP_COMMAND_VERSION, (command_id_),                 \
        (request_token_), HAP_COMMAND_VALUE_UNSET, UINT32_C(0), UINT32_C(1),  \
        (parameter_name_), (normalized_value_), (normalized_value_bytes_)      \
  }

#define HAP_COMMAND_NO_PARAMETER_CONSTRAINTS_INITIALIZER                      \
  {                                                                           \
    sizeof(hap_command_constraints_t), HAP_COMMAND_CONSTRAINTS_VERSION, 0, 0, \
        UINT32_C(0), NULL, HAP_COMMAND_PARAMETER_NONE, UINT32_C(0),            \
        UINT32_C(0)                                                            \
  }

#define HAP_COMMAND_INT32_CONSTRAINTS_INITIALIZER(parameter_name_, min_, max_) \
  {                                                                            \
    sizeof(hap_command_constraints_t), HAP_COMMAND_CONSTRAINTS_VERSION,        \
        (min_), (max_), UINT32_C(0), (parameter_name_),                        \
        HAP_COMMAND_PARAMETER_INT32, UINT32_C(0), UINT32_C(0)                  \
  }

#define HAP_COMMAND_TEXT_CONSTRAINTS_INITIALIZER(parameter_name_, min_, max_) \
  {                                                                           \
    sizeof(hap_command_constraints_t), HAP_COMMAND_CONSTRAINTS_VERSION, 0, 0, \
        UINT32_C(0), (parameter_name_), HAP_COMMAND_PARAMETER_TEXT, (min_),    \
        (max_)                                                                \
  }

/*
 * Product Handler。在调用方的 dispatch 上下文中同步执行，必须遵守该上下文的
 * 延迟和可重入性契约。
 */
typedef hap_status_t (*hap_command_handler_fn)(void *user_data,
                                               const hap_command_t *command);

/* Named text parameters borrowed for synchronous dispatch. No JSON types.
 * Values are NUL terminated; value_bytes excludes NUL. Duplicate names fail.
 * Numeric constraints additionally require strict int32 decimal syntax. */
typedef struct {
  const char *name;
  const char *value;
  uint32_t value_bytes;
} hap_command_parameter_t;

/*
 * 调用方持有的 UTF-8 结果缓冲区，在 dispatch 期间借用。使用
 * HAP_COMMAND_RESULT_INITIALIZER(buffer, capacity) 初始化，容量包含结尾 NUL。
 * Handler 通过 set_text 写入；空间不足返回 BUFFER_TOO_SMALL，不截断文本。
 * Handler 返回状态决定执行是否成功；文本可描述成功或失败的结果。
 * 仅持有 Provider 提供的 ticket 时允许延迟完成，不转移 JSON、图像或音频所有权。
 * version 1 返回 INVALID_ARGUMENT；调用方须使用配套 Header 和 SDK 重新编译。
 */
typedef struct {
  uint32_t size;
  uint32_t version;
  char *buffer;
  uint32_t capacity;
  uint32_t bytes;
  /*
   * Provider 持有的标识，Handler 须在返回前复制。session_id 与识别回调一致。
   * completion_id 为 0 表示不支持延迟完成。仅在向所有者成功投递任务后，
   * 才能设置 deferred=1 并返回 OK。ticket 仅可使用一次，
   * 新一轮输入、中断或断开连接会使其失效。
   */
  uint64_t completion_id;
  uint32_t session_id;
  uint32_t deferred;
} hap_command_result_t;

#define HAP_COMMAND_RESULT_INITIALIZER(buffer_, capacity_)                     \
  {                                                                           \
    sizeof(hap_command_result_t), HAP_COMMAND_RESULT_VERSION, (buffer_),        \
        (capacity_), UINT32_C(0), UINT64_C(0), UINT32_C(0), UINT32_C(0)           \
  }

hap_status_t hap_command_result_set_text(hap_command_result_t *result,
                                        const char *text);
typedef hap_status_t (*hap_command_result_handler_fn)(
    void *context, const hap_command_t *command,
    const hap_command_parameter_t *parameters, uint32_t count,
    hap_command_result_t *result);

/*
 * 注册结果处理器，既有的无参数或单参数处理器仍然有效。
 * rules/count 描述全部可接受的命名参数，allow_unset 表示可选字段；
 * 未知或重复字段会被拒绝。rules 及字符串借用至取消注册，
 * 所有者须串行执行注册、分发和销毁。调用 Handler 前仍由 Policy 检查命令标识。
 * Handler 须完成持久化后才返回成功，或使用 Provider 提供的 ticket 显式延迟完成。
 */
hap_status_t hap_command_router_register_result_handler(
    hap_command_router_t *router, const char *command_id,
    const hap_command_constraints_t *rules, uint32_t count,
    hap_command_response_type_t response_type,
    hap_command_result_handler_fn handler, void *context);

/* 统一的分发结果，用于驱动结果反馈和证据记录。 */
typedef struct {
  uint32_t size;
  uint32_t version;
  uint32_t accepted;           /* 1 表示已授权、已校验并执行了 Handler */
  hap_status_t handler_status; /* accepted 非零时有效 */
  hap_status_t reject_reason;  /* accepted 为零时有效 */
} hap_command_outcome_t;

typedef struct {
  uint32_t size;
  uint32_t version;
  uint32_t capacity; /* 命令表槽位数；0 表示使用内置默认值 */
} hap_command_router_config_t;

typedef struct {
  uint32_t size;
  uint32_t version;
  uint32_t dispatched;
  uint32_t accepted;
  uint32_t rejected_policy;
  uint32_t rejected_unknown;
  uint32_t rejected_validation;
  uint32_t rejected_no_handler;
  uint32_t handler_failures;
} hap_command_router_stats_t;

/*
 * 所有权与并发：policy、handlers 和 user_data 均为借用关系，在注销或销毁前必须
 * 持续有效。register/unregister/dispatch/get_stats/destroy 由 owner 串行调用，
 * 因此 Router 内部不持有锁。Composition 如果从 Provider 回调接收命令，必须保证
 * Handler 有界执行，或将工作投递到自己的 owner task。
 */
/* 创建带安全 Policy 和固定容量命令表的 CommandRouter。 */
hap_status_t hap_command_router_create(const hap_command_router_config_t *config,
                                       const hap_command_policy_t *policy,
                                       hap_command_router_t **out_router);
/* 注册一个命令 ID、参数约束及其 Product Handler。 */
hap_status_t hap_command_router_register(hap_command_router_t *router,
                                         const char *command_id,
                                         const hap_command_constraints_t *constraints,
                                         hap_command_handler_fn handler,
                                         void *user_data);
/*
 * 注册带明确回复契约的命令。产品脚手架和代码生成器应为每条云端命令显式选择
 * response_type，并与云端命令配置保持一致。旧的 register 等价于
 * response_type=IMMEDIATE，保持既有命令不会因 Provider 收到请求令牌而额外
 * 回传执行结果。
 *
 * ON_EXECUTION_RESULT 回传的是同步 Handler 的返回状态。Handler 如果只把工作
 * 投递到异步队列，HAP_OK 仅表示“已受理”，不表示异步业务已经最终完成；需要
 * 最终结果的产品应让 Handler 同步完成，或另行提供异步完成链路。
 */
hap_status_t hap_command_router_register_with_response_type(
    hap_command_router_t *router, const char *command_id,
    const hap_command_constraints_t *constraints,
    hap_command_response_type_t response_type, hap_command_handler_fn handler,
    void *user_data);
/* 注销指定命令 ID；注销后 Router 不再接受该命令。 */
hap_status_t hap_command_router_unregister(hap_command_router_t *router,
                                           const char *command_id);
/*
 * 查询已注册命令的回复契约。只返回产品注册信息，不依据 Provider 请求字段推断。
 */
hap_status_t hap_command_router_get_response_type(
    const hap_command_router_t *router, const char *command_id,
    hap_command_response_type_t *out_response_type);
/* 对命令执行授权、查找、参数校验和同步 Handler 分发。 */
hap_status_t hap_command_router_dispatch(hap_command_router_t *router,
                                         const hap_command_t *command,
                                         hap_command_outcome_t *out_outcome);
/* command uses NO_PARAMETER_INITIALIZER; actual named parameters are separate.
 * result buffer is reset before dispatch. Legacy registrations are supported
 * for zero/one parameter; they leave result text empty for provider defaults.
 * All arguments are borrowed for this synchronous call only. */
hap_status_t hap_command_router_dispatch_parameters(
    hap_command_router_t *router, const hap_command_t *command,
    const hap_command_parameter_t *parameters, uint32_t count,
    hap_command_result_t *result, hap_command_outcome_t *out_outcome);
/* 读取 Router 自创建以来累计的分发和拒绝统计。 */
hap_status_t hap_command_router_get_stats(const hap_command_router_t *router,
                                          hap_command_router_stats_t *out_stats);
/* 销毁 Router；前置条件是所有分发来源均已停止，例如 VoiceSession 已停止。 */
hap_status_t hap_command_router_destroy(hap_command_router_t *router);

#ifdef __cplusplus
}
#endif

#endif
