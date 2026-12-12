/*
 * App Runner —— Product API 层：Product App 生命周期入口
 *
 * Product 通过本文件注册 start / stop / release 回调。
 */
#ifndef HAP_APP_H
#define HAP_APP_H

#include <stdint.h>

#include <hap/error.h>

#ifdef __cplusplus
extern "C" {
#endif

/* App Config 结构体的 ABI 版本号 */
#define HAP_APP_CONFIG_VERSION UINT32_C(1)

/* 不透明句柄：Product 代码只通过指针操作，不可访问内部结构 */
typedef struct hap_app hap_app_t;

/*
 * App 状态机：
 *   CREATED → STARTING → RUNNING → STOPPING → STOPPED → destroy
 *                失败 → FAILED → stop 清理或 destroy
 */
typedef uint32_t hap_app_state_t;

#define HAP_APP_STATE_CREATED   UINT32_C(1) /* 已创建，尚未启动 */
#define HAP_APP_STATE_STARTING  UINT32_C(2) /* 正在启动（on_start 回调中） */
#define HAP_APP_STATE_RUNNING   UINT32_C(3) /* 正在运行 */
#define HAP_APP_STATE_STOPPING  UINT32_C(4) /* 正在停止（on_stop 回调中） */
#define HAP_APP_STATE_STOPPED   UINT32_C(5) /* 已停止，可安全销毁 */
#define HAP_APP_STATE_FAILED    UINT32_C(6) /* 生命周期 Hook 失败，可清理或销毁 */

/*
 * 生命周期回调函数类型。
 * on_start：框架调用后 Product 开始初始化业务逻辑（订阅事件、启动状态机等）
 * on_stop：框架调用后 Product 停止业务逻辑（取消订阅、释放运行时资源等）
 * on_release：App 被销毁时调用，Product 在此释放 user_data 指向的资源
 */
typedef hap_status_t (*hap_app_hook_fn)(void *user_data);
typedef hap_status_t (*hap_app_release_fn)(void *user_data);

/* App 配置：注册生命周期回调和用户上下文 */
typedef struct {
  uint32_t size;    /* 结构体大小 */
  uint32_t version; /* 结构体版本 */
  hap_app_hook_fn on_start;      /* 启动回调，可为 NULL（无需启动逻辑） */
  hap_app_hook_fn on_stop;       /* 停止回调，可为 NULL */
  hap_app_release_fn on_release; /* 销毁回调，可为 NULL；成功后 user_data 被释放 */
  void *user_data;               /* Product 自定义上下文，框架在 App 存活期间借用 */
} hap_app_config_t;

/* 配置必须用该宏初始化，避免新增字段被调用方遗漏 */
#define HAP_APP_CONFIG_INITIALIZER(                                         \
    on_start_, on_stop_, on_release_, user_data_)                          \
  {(uint32_t)sizeof(hap_app_config_t), HAP_APP_CONFIG_VERSION, (on_start_), \
   (on_stop_), (on_release_), (user_data_)}

/*
 * ── 生命周期 ──
 *
 * 生命周期操作由 Owner Task 串行调用，框架不保证线程安全。
 * 状态转换：CREATED → STARTING → RUNNING → STOPPING → STOPPED
 *                └→ FAILED ─────────────────────────────────┘
 *
 * create：验证 config 后创建 App，初始状态为 CREATED。
 *   失败时不调用 on_release，调用方仍负责释放 user_data。
 * start：调用 on_start 回调，成功后进入 RUNNING。
 *   接受 CREATED 或 STOPPED；成功后清除 last_error。
 *   on_start 返回非 HAP_OK 时进入 FAILED 并记录 last_error。
 * stop：调用 on_stop 回调，成功后进入 STOPPED。
 *   接受 RUNNING 或 FAILED；成功后清除 last_error。
 *   on_stop 失败后 App 进入 FAILED；是否已释放/停止资源取决于
 *   Product 回调。后续可从 FAILED 再次调用 stop 重试清理，或直接
 *   调用 destroy 释放剩余资源。
 * get_state：查询当前状态，不改变状态。
 * get_error：查询导致 FAILED 的错误码；仅在 FAILED 时有效。
 * destroy：验证状态后调用 on_release(user_data)；成功后释放 App Handle。
 *   不会隐式 stop；仅允许销毁 CREATED、STOPPED 或 FAILED 状态的 App。
 *   on_release 不得重新进入该 App 的任何 API，且只能在返回 HAP_OK 前释放
 *   user_data。失败时保留 FAILED 状态的 App 供调用方重试。
 */
hap_status_t hap_app_create(const hap_app_config_t *config,
                            hap_app_t **out_app);
hap_status_t hap_app_start(hap_app_t *app);
hap_status_t hap_app_stop(hap_app_t *app);
hap_status_t hap_app_get_state(const hap_app_t *app,
                               hap_app_state_t *out_state);
/*
 * 查询导致 App 进入 FAILED 状态的错误码。
 * 仅在 FAILED 状态下返回 HAP_OK 并填充 out_error；
 * 其他状态返回 HAP_ERROR_INVALID_STATE，out_error 不修改。
 * start/stop 成功后 last_error 被清除，因此从 FAILED 恢复到
 * STOPPED 或 RUNNING 后调用本函数返回 INVALID_STATE。
 */
hap_status_t hap_app_get_error(const hap_app_t *app,
                               hap_status_t *out_error);
hap_status_t hap_app_destroy(hap_app_t *app);

#ifdef __cplusplus
}
#endif

#endif
