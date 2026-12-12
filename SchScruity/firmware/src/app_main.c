#include <stdlib.h>

#include "esp_log.h"

#include <hap/error.h>

static const char *TAG = "hap_firmware";

/*
 * app_main 是 ESP-IDF 原生入口，只依赖 Bootstrap，不直接创建任何业务对象。
 * 这样入口层不会知道 Composition、Product 或具体硬件能力的组装细节。
 */
extern hap_status_t hap_firmware_bootstrap_start(void);

void app_main(void)
{
    /*
     * app_main 运行在 ESP-IDF 的 main task 上。Bootstrap 若加入网络协议栈、加密、
     * 编解码或较深的第三方调用链，必须根据最坏路径的实测栈水位和安全余量配置
     * CONFIG_ESP_MAIN_TASK_STACK_SIZE，或把高栈占用初始化移交给有明确所有权、栈预算和
     * 失败回收路径的专用任务。不要照搬其他产品的固定栈值；修改 sdkconfig.defaults
     * 后还要重新配置，并核对最终生成的 sdkconfig 确实采用了该值。
     */
    hap_status_t const status = hap_firmware_bootstrap_start();
    if (status != HAP_OK)
    {
        /*
         * 空脚手架把根对象启动失败视为不可恢复错误，便于开发阶段立即暴露问题。
         * 产品接入配网、离线模式等能力后，可以在 Bootstrap 中实现降级策略，
         * 但不要在 app_main 里绕过统一生命周期。
         */
        ESP_LOGE(TAG, "bootstrap_start_failed status=%s code=%ld",
                 hap_status_name(status), (long)status);
        abort();
    }

    ESP_LOGI(TAG, "start_ok status=%s", hap_status_name(HAP_OK));
}
