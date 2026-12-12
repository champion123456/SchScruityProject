#include <stddef.h>

#include <hap/error.h>

typedef struct hap_firmware_composition hap_firmware_composition_t;

extern hap_status_t hap_firmware_composition_create(
    hap_firmware_composition_t **out_composition);
extern hap_status_t hap_firmware_composition_start(
    hap_firmware_composition_t *composition);
extern hap_status_t hap_firmware_composition_stop(
    hap_firmware_composition_t *composition);
extern hap_status_t hap_firmware_composition_destroy(
    hap_firmware_composition_t *composition);

/*
 * Bootstrap 只持有整个固件的唯一根对象图。
 * s_start_attempted 记录 Composition 是否进入过 start 流程；即使启动中途失败，
 * 后续 stop 仍可以按照生命周期约定重试未完成的资源回收。
 */
static hap_firmware_composition_t *s_composition = NULL;
static int s_start_attempted = 0;

hap_status_t hap_firmware_bootstrap_start(void)
{
    /* 同一个固件进程只能存在一个根 Composition。 */
    if (s_composition != NULL)
    {
        return HAP_ERROR_INVALID_STATE;
    }

    hap_status_t status =
        hap_firmware_composition_create(&s_composition);
    if (status != HAP_OK)
    {
        s_composition = NULL;
        return status;
    }

    /*
     * create 只建立对象关系，start 才启动任务、驱动和事件源。
     * 先记录“尝试过启动”，确保失败清理不会把部分启动的对象当成纯创建对象。
     */
    s_start_attempted = 1;
    status = hap_firmware_composition_start(s_composition);
    if (status == HAP_OK)
    {
        return HAP_OK;
    }

    /*
     * Composition 负责回滚自身已启动的资源；Bootstrap 随后销毁整个根对象图。
     * 若销毁也失败，保留全局句柄和状态，让调用方仍有机会再次执行 stop。
     */
    hap_status_t const cleanup_status =
        hap_firmware_composition_destroy(s_composition);
    if (cleanup_status == HAP_OK)
    {
        s_composition = NULL;
        s_start_attempted = 0;
        return status;
    }
    return cleanup_status;
}

hap_status_t hap_firmware_bootstrap_stop(void)
{
    if (s_composition == NULL)
    {
        return HAP_ERROR_INVALID_STATE;
    }

    /* 先逆序停止运行资源，再销毁只剩静态关系的对象图。 */
    if (s_start_attempted != 0)
    {
        hap_status_t const status =
            hap_firmware_composition_stop(s_composition);
        if (status != HAP_OK)
        {
            return status;
        }
        s_start_attempted = 0;
    }

    hap_status_t const status =
        hap_firmware_composition_destroy(s_composition);
    if (status == HAP_OK)
    {
        s_composition = NULL;
    }
    return status;
}
