#include <stdlib.h>

#include <hap/app.h>
#include <hap/error.h>

/*
 * Product Context 保存纯业务状态。
 * 空脚手架只有 running 标志；真实产品可在这里组合命令处理器和产品状态，
 * 但平台驱动、网络传输等对象仍应由 Composition 分域持有。
 */
typedef struct
{
    int running;
} hap_firmware_product_t;

static hap_status_t product_start(void *user_data)
{
    /*
     * on_start 只启动 Product 自己拥有的业务资源。
     * 若未来增加多个步骤，每一步失败前都应回滚本函数已经完成的步骤。
     */
    hap_firmware_product_t *product = user_data;
    if (product == NULL || product->running != 0)
    {
        return HAP_ERROR_INVALID_STATE;
    }

    /* 启动成功路径在返回前将业务状态标记为 running。 */
    product->running = 1;
    return HAP_OK;
}

static hap_status_t product_stop(void *user_data)
{
    /*
     * HAP App 会在正常 RUNNING 和启动失败后的 FAILED 状态调用 on_stop。
     * 因此 stop 必须能处理部分初始化状态，并在成功返回前建立回调屏障。
     * 当前示例没有异步资源，清除业务标志即可。
     */
    hap_firmware_product_t *product = user_data;
    if (product == NULL)
    {
        return HAP_ERROR_INVALID_ARGUMENT;
    }

    product->running = 0;
    return HAP_OK;
}

static hap_status_t product_release(void *user_data)
{
    /*
     * release 只释放 Product Context；hap_app_t 对象由 Framework 自己释放。
     * Framework 仅会在 App 已停止后调用该回调。
     */
    free(user_data);
    return HAP_OK;
}

hap_status_t hap_firmware_product_create(hap_app_t **out_product)
{
    /* 输出参数先清空，确保任何失败路径都不会泄漏半成品句柄。 */
    if (out_product == NULL)
    {
        return HAP_ERROR_INVALID_ARGUMENT;
    }
    *out_product = NULL;

    hap_firmware_product_t *product = calloc(1, sizeof(*product));
    if (product == NULL)
    {
        return HAP_ERROR_NO_MEMORY;
    }

    /*
     * HAP_APP_CONFIG_INITIALIZER 把业务生命周期接入 Framework 持有的 App。
     * Product Context 的所有权在 hap_app_create 成功后转交给 App；
     * 创建失败时仍由本函数负责释放。
     */
    hap_app_config_t const config = HAP_APP_CONFIG_INITIALIZER(
        product_start, product_stop, product_release, product);
    hap_status_t const status = hap_app_create(&config, out_product);
    if (status != HAP_OK)
    {
        free(product);
    }
    return status;
}
