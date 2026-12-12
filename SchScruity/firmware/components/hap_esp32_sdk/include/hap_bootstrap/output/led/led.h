/*
 * LED Bootstrap —— Composition 层：LED 生命周期管理
 */
#ifndef HAP_BOOTSTRAP_OUTPUT_LED_H
#define HAP_BOOTSTRAP_OUTPUT_LED_H

#include <hap/error.h>
#include <hap/output/led/led.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Composition Owner 串行管理生命周期：
 * LED start -> Runtime start -> LED activate；
 * LED quiesce -> Runtime stop -> LED stop -> LED destroy。
 * activate 成功前和 quiesce 返回后均不允许 Product 提交 LED 命令。
 */
hap_status_t hap_bootstrap_led_start(hap_led_t *led);
hap_status_t hap_bootstrap_led_activate(hap_led_t *led);
hap_status_t hap_bootstrap_led_quiesce(hap_led_t *led);
hap_status_t hap_bootstrap_led_stop(hap_led_t *led);
hap_status_t hap_bootstrap_led_destroy(hap_led_t *led);

#ifdef __cplusplus
}
#endif

#endif
