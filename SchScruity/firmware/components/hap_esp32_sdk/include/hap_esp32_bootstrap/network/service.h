/* ESP32 配网服务：供 Composition 复用唯一 Network 的生命周期与消费者屏障。 */
#ifndef HAP_ESP32_BOOTSTRAP_NETWORK_SERVICE_H
#define HAP_ESP32_BOOTSTRAP_NETWORK_SERVICE_H

#include <stdbool.h>
#include <stdint.h>
#include <hap_esp32_bootstrap/network/wifi_provisioning.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 服务拥有的生命周期句柄，destroy 成功后失效。 */
typedef struct hap_esp32_network_service hap_esp32_network_service_t;

/* 三个回调均必填、同步、可重复调用；context 存活到 destroy 成功。
 * stop 停稳全部 Network 借用者；release 释放其对象；ready 在初次创建或
 * 恢复出厂替换 Network 后重新接线。ready 失败也必须可由 stop/release 清理。
 * 回调不可重入本服务的生命周期方法。 */
typedef struct {
    void *context; /* 借用的回调上下文。 */
    hap_status_t (*stop_consumers)(void *); /* 同步停止屏障，返回 OK 后借用者已停稳。 */
    hap_status_t (*release_consumers)(void *); /* 释放借用者，失败保留资源供重试。 */
    hap_status_t (*network_ready)(void *, hap_network_t *); /* 接线借用的 Network，不转移所有权。 */
} hap_esp32_network_service_ports_t;

/* 当前配置 ABI 版本；其他版本由 create 返回 UNSUPPORTED。 */
#define HAP_ESP32_NETWORK_SERVICE_CONFIG_VERSION UINT32_C(1)
/* create 的输入配置，使用下方初始化宏后填入必需的 ports。 */
typedef struct {
    uint32_t size; /* 必须等于 sizeof(hap_esp32_network_service_config_t)。 */
    uint32_t version; /* 必须为 CONFIG_VERSION。 */
    /* 配置按值复制，所有字符串和 observer.user_data 借用到 destroy 成功。
     * 服务保留原 observer，并在内部状态跟踪之后转发事件；沿用 Provisioning
     * 回调限制，不得从 observer 中调用服务生命周期或修改配置字符串。 */
    hap_esp32_wifi_provisioning_config_t wifi;
    hap_esp32_network_service_ports_t ports; /* 按值复制；回调及 context 借用到销毁成功。 */
} hap_esp32_network_service_config_t;
/* 初始化 ABI 与默认配网配置；timeout_ms_ 为 station 连接超时（毫秒），
 * 取值约束同 WIFI_PROVISIONING_CONFIG_INITIALIZER；ports 为空，调用方必须填入。 */
#define HAP_ESP32_NETWORK_SERVICE_CONFIG_INITIALIZER(timeout_ms_) \
    {(uint32_t)sizeof(hap_esp32_network_service_config_t), \
     HAP_ESP32_NETWORK_SERVICE_CONFIG_VERSION, \
     HAP_ESP32_WIFI_PROVISIONING_CONFIG_INITIALIZER((timeout_ms_), NULL, NULL), \
     {NULL, NULL, NULL, NULL}}

/* 当前状态输出 ABI 版本；其他版本由 status 返回 UNSUPPORTED。 */
#define HAP_ESP32_NETWORK_SERVICE_STATUS_VERSION UINT32_C(1)
/* 串行控制任务读取的瞬时快照；不持有 Network 引用。 */
typedef struct {
    uint32_t size; /* 必须等于 sizeof(hap_esp32_network_service_status_t)。 */
    uint32_t version; /* 必须为 STATUS_VERSION。 */
    bool active; /* Network 已启动且未 quiesce，不等于已联网。 */
    bool online; /* Network 与 Provisioning 均 ONLINE，且无重新配网请求。 */
    bool awaiting_credentials; /* 活动且无 reset 时，Provisioning 正等待凭据。 */
    bool reset_pending; /* 恢复出厂未完成，须重试 factory_reset，不能 resume。 */
    bool start_failed; /* Network 启动失败，须先 pause 完成清理再 resume。 */
    bool quiesced; /* 已 quiesce 但 stop 未完成，须重试 pause。 */
} hap_esp32_network_service_status_t;
/* 初始化输出 ABI 元数据及全 false 状态；调用 status 后才代表实际快照。 */
#define HAP_ESP32_NETWORK_SERVICE_STATUS_INITIALIZER \
    {(uint32_t)sizeof(hap_esp32_network_service_status_t), \
     HAP_ESP32_NETWORK_SERVICE_STATUS_VERSION, false, false, false, false, false, false}

/* 服务拥有唯一 Wi-Fi Network，不增加轮询任务；普通控制任务串行调用全部方法，
 * 不能在 SDK/audio/UI 回调或 ISR 中执行阻塞生命周期操作。查询也不能与
 * pause/reset/destroy 并发，只有 connection_epoch 可跨任务读取。
 * create 不启动 Network；非法参数返回 INVALID_ARGUMENT，版本不支持返回
 * UNSUPPORTED，分配失败返回 NO_MEMORY，其余下游错误原样返回。
 * 失败时非 NULL 输出保留未完成资源，必须重试 destroy；不得只释放回调上下文。
 * 不得同时另建 Wi-Fi Owner，也不得直接操作借出的 Network 生命周期。 */
hap_status_t hap_esp32_bootstrap_network_service_create(
    const hap_esp32_network_service_config_t *, hap_esp32_network_service_t **);
/* connect_saved=false 只启动配网运行时，可随后 reprovision；true 异步提交连接。
 * 已受理连接的重复 resume 不清除 SDK 自动恢复状态。未完成 reset 拒绝 resume。 */
hap_status_t hap_esp32_bootstrap_network_service_resume(hap_esp32_network_service_t *, bool connect_saved);
/* 停稳消费者，再 disconnect/quiesce/stop；失败保留资源，可重试。 */
hap_status_t hap_esp32_bootstrap_network_service_pause(hap_esp32_network_service_t *);
/* 先停稳消费者，再异步请求 Portal；ALREADY_EXISTS 视为已受理。 */
hap_status_t hap_esp32_bootstrap_network_service_reprovision(hap_esp32_network_service_t *);
/* 仅删除 wifi 配置指定的 NVS key，然后重建 Network 并接线、启动。
 * 不清除其他产品设置。失败保留 reset_pending；重试本函数完成整个事务，
 * 未完成前不允许普通连接。初始 fallback 凭据仍按 wifi 配置生效。 */
hap_status_t hap_esp32_bootstrap_network_service_factory_reset(hap_esp32_network_service_t *);
/* out 必须用初始化宏初始化。online 同时要求 Network/Provisioning ONLINE
 * 且没有 reprovision_pending；reset_pending 时不解引用旧 Network。 */
hap_status_t hap_esp32_bootstrap_network_service_status(
    hap_esp32_network_service_t *, hap_esp32_network_service_status_t *);
/* out 使用 HAP_NETWORK_PROVISIONING_STATUS_INITIALIZER；无有效对象或 reset
 * 未完成返回 INVALID_STATE。普通任务查询，调用方排除 reset/destroy 并发。 */
hap_status_t hap_esp32_bootstrap_network_service_provisioning_status(
    hap_esp32_network_service_t *, hap_network_provisioning_status_t *);
/* 是否有未完成的恢复出厂事务；true 时重试 factory_reset。NULL 返回 false。
 * 串行控制任务查询，不与生命周期操作并发。 */
bool hap_esp32_bootstrap_network_service_reset_pending(const hap_esp32_network_service_t *);
/* 是否因启动失败或 quiesce 后 stop 未完成而需先 pause；不包含 reset_pending，
 * 也不能判断 create 是否成功。NULL 返回 false；串行控制任务查询。 */
bool hap_esp32_bootstrap_network_service_needs_recovery(const hap_esp32_network_service_t *);
/* 取走初次/手动连接失败计数，输出最近错误；曾 ONLINE 后由 SDK 自动恢复的
 * 失败不计入。重试次数/间隔策略由调用方维护；NULL 参数返回 0。 */
uint32_t hap_esp32_bootstrap_network_service_take_failures(hap_esp32_network_service_t *, hap_status_t *);
/* 在串行控制任务同步执行 ports.stop_consumers 屏障，可重复调用；不停止 Network。
 * NULL 返回 INVALID_ARGUMENT，回调结果原样返回；失败后可重试，不从回调或 ISR 调用。 */
hap_status_t hap_esp32_bootstrap_network_service_stop_consumers(hap_esp32_network_service_t *);
/* 调用方拥有两个 Frame 引用；不缓存、不保留 UI，不代表 Portal 已就绪。
 * 其他参数/格式/错误契约同 wifi_provisioning_create_qr_frames。 */
hap_status_t hap_esp32_bootstrap_network_service_create_qr_frames(
    hap_esp32_network_service_t *, hap_media_frame_t **access, hap_media_frame_t **portal);
/* 借用句柄，reset/destroy 会失效；NULL 服务返回 NULL。 */
hap_network_t *hap_esp32_bootstrap_network_service_network(hap_esp32_network_service_t *);
/* 原子读取短期命令代次，链路切换、停止、重配和替换时改变；可回绕，
 * 不可持久化；对象销毁需外部屏障。NULL 返回 0。 */
uint32_t hap_esp32_bootstrap_network_service_connection_epoch(const hap_esp32_network_service_t *);
/* pause 并清除失败计数/自动恢复跟踪。 */
hap_status_t hap_esp32_bootstrap_network_service_stop(hap_esp32_network_service_t *);
/* stop、release 消费者后销毁 Network。成功释放服务；失败必须保留并重试。
 * NULL 返回 OK。除另行说明外 NULL 参数返回 INVALID_ARGUMENT，下游错误原样返回。 */
hap_status_t hap_esp32_bootstrap_network_service_destroy(hap_esp32_network_service_t *);

#ifdef __cplusplus
}
#endif
#endif
