#include <stdlib.h>

#include <hap/app.h>
#include <hap/error.h>

#include "credentials.h"
#ifdef HAP_ENABLE_MEMORY_DIAGNOSTICS
#include <hap_bootstrap/diagnostics/memory.h>
#include <hap_esp32_bootstrap/diagnostics/memory.h>
#include <inttypes.h>
#include <stdio.h>
#endif

/*
 * 顶层 Composition 只描述对象关系和生命周期顺序。
 * 后续加入 Button、Transport、LED 等能力时，将各自实现放在同目录的独立 .c
 * 文件中，避免把能力细节继续堆进本文件。
 */
struct hap_firmware_composition
{
    /* Product 是当前空脚手架唯一的业务对象，后续能力应按域聚合字段。 */
    hap_app_t *product;
#ifdef HAP_ENABLE_MEMORY_DIAGNOSTICS
    hap_memory_diagnostics_t *memory;
#endif
    int credentials_ready;
    /*
     * 该标志记录 Product 是否进入过 start，而不只记录是否成功 RUNNING。
     * 启动失败可能留下待清理资源，因此只有 stop 成功后才能清零。
     */
    int product_start_attempted;
};

typedef struct hap_firmware_composition hap_firmware_composition_t;

extern hap_status_t hap_firmware_product_create(hap_app_t **out_product);

hap_status_t hap_firmware_composition_create(
    hap_firmware_composition_t **out_composition)
{
    /*
     * create 阶段只分配被动对象、建立所有权和可静态声明的依赖关系，不启动任务、
     * Provider、驱动或事件源。需要在 start 中完成的回调绑定仍由对应 owner 负责。
     * 先完成整张对象图再激活，可以让创建失败直接逆序销毁而不处理并发回调。
     *
     * 接入 Bailian Provider 时使用
     * hap_esp32_bootstrap_bailian_qwen_mmi_create_managed()：bring-up 深调用
     * 跑在框架管理的大栈任务上，不要自建任务直接调裸 create（栈预算门禁
     * 会要求引用 HAP_ESP32_BAILIAN_QWEN_MMI_MIN_BRINGUP_STACK_BYTES 的静态断言）。
     */
    if (out_composition == NULL)
    {
        return HAP_ERROR_INVALID_ARGUMENT;
    }
    *out_composition = NULL;

    hap_firmware_composition_t *composition =
        calloc(1, sizeof(*composition));
    if (composition == NULL)
    {
        return HAP_ERROR_NO_MEMORY;
    }

    hap_status_t status = hap_firmware_credentials_bootstrap();
    if (status != HAP_OK)
    {
        free(composition);
        return status;
    }
    composition->credentials_ready =
        hap_firmware_credentials_store() != NULL;

    status =
        hap_firmware_product_create(&composition->product);
    if (status != HAP_OK)
    {
        if (composition->credentials_ready != 0)
        {
            (void)hap_firmware_credentials_shutdown();
        }
        free(composition);
        return status;
    }

#ifdef HAP_ENABLE_MEMORY_DIAGNOSTICS
    const hap_esp32_memory_config_t memory_config = {
        sizeof(memory_config), HAP_ESP32_MEMORY_CONFIG_VERSION,
        HAP_ESP32_MEMORY_INSTALL_FAILURE_HOOK};
    /* Replace this factory with hap_memory_backend_create() for a custom SPI.
     * Existing IDF hook owners instead select FORWARD and forward failures. */
    status = hap_esp32_bootstrap_memory_diagnostics_create(
        &memory_config, &composition->memory);
    if (status != HAP_OK) {
        (void)hap_app_destroy(composition->product);
        if (composition->credentials_ready) (void)hap_firmware_credentials_shutdown();
        free(composition);
        return status;
    }
#endif
    *out_composition = composition;
    return HAP_OK;
}

hap_status_t hap_firmware_composition_start(
    hap_firmware_composition_t *composition)
{
    /*
     * Composition 按依赖顺序启动各能力；空脚手架目前只有 Product。接入聚合对象
     * 时，以该对象的公开 start 契约为准：如果它负责启动借用的 Provider、Sink、
     * Source 或其他子依赖，Composition 不得提前单独启动这些对象，否则会造成
     * 重复 start 和部分激活状态。非聚合对象则先启动下游消费者，最后启动会产生
     * 事件或数据的 Source，并记录每个成功步骤供失败时逆序回滚。
     */
    if (composition == NULL || composition->product == NULL ||
        composition->product_start_attempted != 0)
    {
        return HAP_ERROR_INVALID_STATE;
    }

#ifdef HAP_ENABLE_MEMORY_DIAGNOSTICS
    hap_status_t memory_status = hap_bootstrap_memory_diagnostics_start(composition->memory);
    if (memory_status != HAP_OK) return memory_status;
    hap_memory_snapshot_t sample = HAP_MEMORY_SNAPSHOT_INITIALIZER;
    memory_status = hap_memory_diagnostics_snapshot(composition->memory, &sample);
    if (memory_status == HAP_OK)
        printf("HAP_MEMORY sample_us=%" PRIu64 " dma_free=%" PRIu64
               " dma_largest=%" PRIu64 "\n", sample.timestamp_us,
               sample.dma.free_bytes, sample.dma.largest_free_block_bytes);
#endif
    composition->product_start_attempted = 1;
    hap_status_t const status = hap_app_start(composition->product);
    if (status == HAP_OK)
    {
        return HAP_OK;
    }

    /*
     * HAP App 的接口约定：on_start 失败后 App 进入 FAILED 状态，此时必须调用
     * hap_app_stop() 清理启动过程中留下的资源。stop 同时接受 RUNNING 和 FAILED，
     * 所以这里不是停止一个”从未启动”的对象，而是在做正式的失败回滚。
     */
    hap_status_t const cleanup_status = hap_app_stop(composition->product);
    if (cleanup_status == HAP_OK)
    {
        composition->product_start_attempted = 0;
#ifdef HAP_ENABLE_MEMORY_DIAGNOSTICS
        (void)hap_bootstrap_memory_diagnostics_stop(composition->memory);
#endif
        return status;
    }
    return cleanup_status;
}

hap_status_t hap_firmware_composition_stop(
    hap_firmware_composition_t *composition)
{
    /*
     * stop 必须可用于正常停止，也必须可重试上一次未完成的失败回滚。先阻止 Source
     * 产生新事件，再建立 Provider/回调屏障并排空或打断 Sink，最后逆序停止其余
     * 依赖；聚合对象内部拥有的停止顺序仍由其公开 stop 契约负责。
     */
    if (composition == NULL)
    {
        return HAP_ERROR_INVALID_ARGUMENT;
    }
    if (composition->product_start_attempted == 0)
    {
        return HAP_OK;
    }

    hap_status_t const status = hap_app_stop(composition->product);
    if (status == HAP_OK)
    {
        composition->product_start_attempted = 0;
#ifdef HAP_ENABLE_MEMORY_DIAGNOSTICS
        return hap_bootstrap_memory_diagnostics_stop(composition->memory);
#endif
    }
    return status;
}

hap_status_t hap_firmware_composition_destroy(
    hap_firmware_composition_t *composition)
{
    /*
     * destroy 只处理已经停止的对象；如果还有资源没停干净就拒绝销毁，
     * 防止跳过 stop 应该完成的回调屏障和资源回收。
     */
    if (composition == NULL ||
        composition->product_start_attempted != 0)
    {
        return HAP_ERROR_INVALID_STATE;
    }

#ifdef HAP_ENABLE_MEMORY_DIAGNOSTICS
    if (composition->memory != NULL) {
        hap_status_t const status = hap_bootstrap_memory_diagnostics_destroy(composition->memory);
        if (status != HAP_OK) return status;
        composition->memory = NULL;
    }
#endif
    if (composition->product != NULL)
    {
        hap_status_t const status = hap_app_destroy(composition->product);
        if (status != HAP_OK)
        {
            return status;
        }
        composition->product = NULL;
    }

    if (composition->credentials_ready != 0)
    {
        hap_status_t const credentials_status =
            hap_firmware_credentials_shutdown();
        if (credentials_status != HAP_OK)
        {
            return credentials_status;
        }
        composition->credentials_ready = 0;
    }
    free(composition);
    return HAP_OK;
}
