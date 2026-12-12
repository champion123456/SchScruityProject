#ifndef HAP_BOOTSTRAP_KWS_LISTENER_H
#define HAP_BOOTSTRAP_KWS_LISTENER_H

#include <stddef.h>
#include <hap/kws.h>
#include <hap/input/action.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAP_KWS_LISTENER_CONFIG_VERSION UINT32_C(1)
typedef struct {
  uint32_t size;
  uint32_t version;
  hap_audio_source_t *source;
  hap_kws_detector_t *detector;
  /* 可选 VOICE_WAKE，提示读取持久结果；Action 本身不携带检测 generation。 */
  hap_input_action_ingress_t *action_ingress;
  uint32_t frame_samples;
  uint32_t worker_stack_bytes; /* 0 使用平台默认；单位为字节。 */
} hap_kws_listener_config_t;
#define HAP_KWS_LISTENER_CONFIG_INITIALIZER(source_, detector_) \
  {(uint32_t)sizeof(hap_kws_listener_config_t), HAP_KWS_LISTENER_CONFIG_VERSION, \
   (source_), (detector_), NULL, UINT32_C(320), UINT32_C(0)}

/*
 * create 被动复制配置；借用停止的 Source/Detector，格式必须是 16 kHz
 * mono S16_LE，frame_samples 为 1..1600。Source 必须提供受控 Audio 生命周期
 * （prepare/activate/限时 stop），缺失返回 UNSUPPORTED。任一对象被 VoiceSession/其他运行器
 * 占用时拒绝，不允许双 Owner。Source、Detector、非空 Action Ingress 均借用
 * 到 Listener destroy 成功；stop 成功不解除借用，stop 失败期间也必须存活。
 * start 只分配线程/队列/帧缓冲，成功时清除两个 error 并进入 PAUSED；Product
 * arm 才激活采集/检测。start 只接受 STOPPED，其他状态返回 INVALID_STATE。
 * start 失败若回滚完整则 STOPPED，否则 QUIESCING，允许 stop 收尾，不能 destroy。
 * stop 接受所有状态，取消 arm/未发布通知，跨越 pull/feed/Provider 回调和
 * 通知提交屏障，然后销毁执行资源到 STOPPED；失败保留 QUIESCING 与所有
 * 借用，允许重试。stop 在 STOPPED 幂等成功。成功 stop 清除检测时间/通知，
 * 保留最后 generation；新 arm 不复用它。停止阶段首个错误保留到成功重启。
 *
 * 运行失败分类：Source pull 的 TIMEOUT/WOULD_BLOCK 是正常等待，保持 ARMED；
 * 拉到有效帧才 feed。Source start 错误、持续输入的 END_OF_STREAM、其他 pull
 * 错误、Detector start/feed 错误或非法结果：记录首错，QUIESCING，停止输入/
 * 检测后 FAILED。
 * 仅采信仍属于该 generation 且仍在 ARMING/ARMED 的运行结果。pause/stop
 * 接纳后，旧 start/pull/feed 的迟到结果（包括错误）不改变收尾目标；ARMED
 * 下未请求取消却返回 CANCELLED 则按故障处理。停止屏障自身的失败仍是故障。
 * 自动收尾时，Source/Detector stop 失败或超时：保持 QUIESCING、保留资源并
 * 最多尝试 3 次且合计不超过 3 秒；耗尽后保持 QUIESCING，等待显式 stop
 * 唤醒下一轮清理。检测命中后若停稳失败也不得发布 DETECTED。发生收尾
 * 错误的本轮停稳后为 FAILED，即使最初由 pause 或命中触发，也不改回正常结果。
 * Bootstrap stop 的目标始终为 STOPPED：失败保持 QUIESCING，重试完成全部
 * 屏障并释放执行资源后进入 STOPPED；保留首错供查询，不回到 FAILED。stop
 * 的锁等待、任务 join/destroy、队列 destroy 失败同样保留首错；返回失败后
 * 状态查询必须反映 QUIESCING，不能继续暴露可用的 ARMING/ARMED。
 * 显式 stop 每轮最多尝试 3 次，耗尽返回本轮首个清理错误；UINT32_MAX
 * 也不在本轮清理失败后无限等待线程退出。失败保留执行资源和借用，下一次
 * stop 独立重试；旧轮迟到错误不结束新一轮，持久 status.error 仍保留首错。
 * 请求优先于运行期自动收尾，迟到的检测结果不能改变停止目标。
 * FAILED 只接受状态查询和 Bootstrap stop，stop/start 后才允许 arm。
 * 查询失败不更改状态；错误详情见 hap/kws.h。Source/Detector 必须均停止才能
 * 开始共享硬件的下一轮播放。所有状态快照原子发布。
 *
 * VOICE_WAKE 仅在 DETECTED 后提交。WOULD_BLOCK 写 notification_error，有界
 * 最多尝试 3 次，耗尽后保留通知错误供查询，并允许 stop 取消；
 * 其他提交错误停止重试，写 notification_error，保持 DETECTED，轮询仍可消费。
 * 入队成功清除 notification_error。每轮至多一次成功提交，无 PCM/任意载荷。
 * generation 隔离 Listener 内部旧 PCM、命令和未接管结果；Detector 的执行
 * generation 由 Detector 分配，与 status.generation 不要求同值。
 * 一旦 Action Ingress 返回 HAP_OK，Action 即归 Input Runtime，pause/rearm/
 * stop 不撤销它。它仅提示读取持久结果，不携带原轮次；禁止把最新快照的
 * generation 解释成该 Action 的来源代号。Product 按结果 generation 消费一次，
 * 已消费/无 DETECTED 则忽略通知；不把查询和通知分别算两次唤醒。
 * start/stop 的 timeout_ms 是含锁等待的整个调用预算；超时不提前释放借用，
 * 也不允许迟到的 start/arm 重新激活输入。实现策略由平台决定。
 * 每轮 arm 的准备预算从成功接纳起计 5 秒，包含 Worker 调度等待；Source
 * prepare 完成后，在与 pause/stop 接纳
 * 串行的互斥区重新检查取消和截止时间，再提交非阻塞 activate。
 * Composition 串行管理生命周期；成功 stop 后可 start。destroy 仅接受
 * STOPPED/未 start 对象；成功指针失效，失败保留对象。查询可与运行并发，
 * 销毁前调用方须停止查询。有效 out 指针在 create 失败时置 NULL。
 * destroy 一旦开始释放资源，即使失败也只允许重试 destroy，借用保持到成功。
 */
hap_status_t hap_bootstrap_kws_listener_create(
    const hap_kws_listener_config_t *config, hap_kws_listener_t **out_listener);
hap_status_t hap_bootstrap_kws_listener_start(
    hap_kws_listener_t *listener, uint32_t timeout_ms);
hap_status_t hap_bootstrap_kws_listener_stop(
    hap_kws_listener_t *listener, uint32_t timeout_ms);
hap_status_t hap_bootstrap_kws_listener_destroy(hap_kws_listener_t *listener);

#ifdef __cplusplus
}
#endif
#endif
