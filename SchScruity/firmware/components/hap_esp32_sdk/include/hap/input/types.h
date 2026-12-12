/*
 * 输入子系统的共享基础类型：事件 ID、阶段（Phase）、标识符约束。
 */
#ifndef HAP_INPUT_TYPES_H
#define HAP_INPUT_TYPES_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 输入标识符（如 "button.power"）的最大字节数，不含末尾 '\0' */
#define HAP_INPUT_IDENTIFIER_MAX_BYTES UINT32_C(95)

/*
 * 输入事件 ID 在一次 HAP Runtime Generation 内跨所有 Input Capability
 * 实例唯一。Runtime Generation 结束后允许重新使用旧值，因此它不负责
 * 跨重启、跨进程或跨设备唯一性。ID 只用于身份和因果引用；跨执行器的
 * 时间顺序必须使用 occurred_at_us，不能比较 ID 大小推断。
 *
 * 每个派生事件必须获得新的 event_id，并通过其契约中的
 * source_event_id 引用直接上游事件，不能沿整条处理链复用同一个 ID。
 */
typedef uint64_t hap_input_event_id_t;
#define HAP_INPUT_EVENT_ID_INVALID UINT64_C(0) /* 无效事件 ID，0 永远不合法 */

typedef uint32_t hap_input_phase_t;

/*
 * 用 #define 宏 + uint32_t 而不是 C 的 enum，是因为 enum 的底层类型由
 * 编译器实现决定（可能是 int 也可能是 unsigned int），无法保证固定宽度。
 * 对嵌入式系统，类型确定性很重要——跨平台 ABI、寄存器写入、序列化都依赖
 * 精确的位宽，所以这里用宏配合 uint32_t 来锁定类型。
 */
#define HAP_INPUT_PHASE_BEGAN      UINT32_C(1)   /* 开始：如按下按键 */
#define HAP_INPUT_PHASE_ENDED      UINT32_C(2)   /* 结束：如松开按键 */
#define HAP_INPUT_PHASE_COMPLETED  UINT32_C(3)   /* 完成：一次完整操作（按下+松开） */
#define HAP_INPUT_PHASE_TRIGGERED  UINT32_C(4)   /* 触发：单次瞬时触发 */
#define HAP_INPUT_PHASE_REPEATED   UINT32_C(5)   /* 重复：如长按后连续触发 */
#define HAP_INPUT_PHASE_CANCELLED  UINT32_C(6)   /* 取消：操作被外部事件打断 */

/* 时长未知的哨兵值，单位微秒；用 uint64_t 最大值表示"无法确定时长" */
#define HAP_INPUT_DURATION_UNKNOWN_US UINT64_MAX

/*
 * 输入标识符是非空的、以点分隔的 ASCII 名称，长度不超过
 * HAP_INPUT_IDENTIFIER_MAX_BYTES（不含末尾 '\0'）。
 * 标识符描述产品语义（如 "button.power"），禁止使用 GPIO 编号、
 * 电平值或平台原生句柄。
 */

#ifdef __cplusplus
}
#endif

#endif
