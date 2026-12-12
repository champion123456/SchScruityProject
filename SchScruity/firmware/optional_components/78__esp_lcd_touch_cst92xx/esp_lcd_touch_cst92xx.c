/*
 * SPDX-License-Identifier: MIT
 * Copyright 2026 MicroPixel contributors
 *
 * CST92xx protocol behavior is based on the Hynitron controller protocol and
 * was cross-checked against SensorLib's MIT-licensed TouchDrvCST92xx driver.
 */

#include "esp_lcd_touch_cst92xx.h"

#include <stdlib.h>
#include <string.h>

#include "driver/gpio.h"
#include "esp_check.h"
#include "esp_heap_caps.h"
#include "esp_lcd_panel_io.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define CST92XX_REPORT_REGISTER 0xD000U
#define CST92XX_COMMAND_MODE_REGISTER 0xD101U
#define CST92XX_CHECKCODE_REGISTER 0xD1FCU
#define CST92XX_RESOLUTION_REGISTER 0xD1F8U
#define CST92XX_PROJECT_ID_REGISTER 0xD204U

#define CST92XX_ACK_VALUE 0xABU
#define CST92XX_MAX_TOUCH_POINTS ESP_LCD_TOUCH_CST92XX_MAX_POINTS
#define CST92XX_REPORT_LENGTH (CST92XX_MAX_TOUCH_POINTS * 5U + 5U)
#define CST92XX_MAX_RETRIES 3U
#define CST92XX_IDENTITY_MAX_ATTEMPTS 3U

#define CST9217_CHIP_ID 0x9217U
#define CST9220_CHIP_ID 0x9220U

static const char* TAG = "cst92xx";

typedef enum {
    CST92XX_DIAG_READ,
    CST92XX_DIAG_ACK,
    CST92XX_DIAG_HEADER_ACK,
    CST92XX_DIAG_MISSING_MARKER,
    CST92XX_DIAG_NO_NEW_REPORT,
    CST92XX_DIAG_COUNT,
} cst92xx_diag_reason_t;

/* Diagnostic counters are shared by this component. The board's single reader
 * calls this after the existing operation; diagnostics never access the bus. */
static void cst92xx_log_rejection(cst92xx_diag_reason_t reason, esp_err_t error, const uint8_t* report) {
    static struct {
        uint32_t errors;
        uint32_t last_log_ms;
    } diagnostics[CST92XX_DIAG_COUNT];
    static const char* const reasons[CST92XX_DIAG_COUNT] = {
        "read", "ack", "header_ack", "missing_marker", "no_new_report",
    };
    const uint32_t now = esp_log_timestamp();
    const uint32_t errors = ++diagnostics[reason].errors;
    if (errors != 1U && (uint32_t)(now - diagnostics[reason].last_log_ms) < 1000U) return;
    diagnostics[reason].last_log_ms = now;

    char hex[CST92XX_REPORT_LENGTH * 2U + 1U];
    static const char digits[] = "0123456789abcdef";
    if (report != NULL) {
        for (size_t i = 0; i < CST92XX_REPORT_LENGTH; ++i) {
            hex[i * 2U] = digits[report[i] >> 4U];
            hex[i * 2U + 1U] = digits[report[i] & 0x0FU];
        }
        hex[CST92XX_REPORT_LENGTH * 2U] = '\0';
    } else {
        hex[0] = '\0';
    }
    ESP_LOGW(TAG, "CST92XX_DIAG reason=%s error=%s occurrences=%lu errors=%lu report_valid=%u report_bytes=%u count_field=%u report=%s",
             reasons[reason], esp_err_to_name(error), (unsigned long)errors,
             reason == CST92XX_DIAG_NO_NEW_REPORT ? 0UL : (unsigned long)errors, report != NULL ? 1U : 0U,
             report != NULL ? (unsigned)CST92XX_REPORT_LENGTH : 0U,
             report != NULL ? (unsigned)(report[5] & 0x7FU) : 0U, report != NULL ? hex : "unavailable");
}

static esp_err_t cst92xx_read_data(esp_lcd_touch_handle_t touch);
static bool cst92xx_get_xy(esp_lcd_touch_handle_t touch, uint16_t* x, uint16_t* y, uint16_t* strength,
                           uint8_t* point_count, uint8_t max_point_count);
static esp_err_t cst92xx_get_track_id(esp_lcd_touch_handle_t touch, uint8_t* track_id, uint8_t point_count);
static esp_err_t cst92xx_delete(esp_lcd_touch_handle_t touch);

static esp_err_t cst92xx_read_register(esp_lcd_touch_handle_t touch, uint16_t reg, uint8_t* data, size_t length);
static esp_err_t cst92xx_write_register(esp_lcd_touch_handle_t touch, uint16_t reg, const uint8_t* data, size_t length);
static esp_err_t cst92xx_reset(esp_lcd_touch_handle_t touch);
static esp_err_t cst92xx_read_identity(esp_lcd_touch_handle_t touch);

esp_err_t esp_lcd_touch_new_i2c_cst92xx(const esp_lcd_panel_io_handle_t io, const esp_lcd_touch_config_t* config,
                                        esp_lcd_touch_handle_t* out_touch) {
    ESP_RETURN_ON_FALSE(io != NULL && config != NULL && out_touch != NULL, ESP_ERR_INVALID_ARG, TAG,
                        "invalid arguments");
    ESP_RETURN_ON_FALSE(CONFIG_ESP_LCD_TOUCH_MAX_POINTS >= CST92XX_MAX_TOUCH_POINTS, ESP_ERR_NOT_SUPPORTED, TAG,
                        "esp_lcd_touch point capacity is too small");

    esp_err_t status = ESP_OK;
    esp_lcd_touch_handle_t touch = heap_caps_calloc(1U, sizeof(esp_lcd_touch_t), MALLOC_CAP_DEFAULT);
    ESP_RETURN_ON_FALSE(touch != NULL, ESP_ERR_NO_MEM, TAG, "allocate touch controller failed");

    touch->io = io;
    touch->read_data = cst92xx_read_data;
    touch->get_xy = cst92xx_get_xy;
    touch->get_track_id = cst92xx_get_track_id;
    touch->del = cst92xx_delete;
    touch->data.lock.owner = portMUX_FREE_VAL;
    memcpy(&touch->config, config, sizeof(*config));

    if (touch->config.int_gpio_num != GPIO_NUM_NC) {
        const gpio_config_t interrupt_config = {
            .pin_bit_mask = BIT64(touch->config.int_gpio_num),
            .mode = GPIO_MODE_INPUT,
            .pull_up_en = GPIO_PULLUP_DISABLE,
            .pull_down_en = GPIO_PULLDOWN_DISABLE,
            .intr_type = touch->config.levels.interrupt ? GPIO_INTR_POSEDGE : GPIO_INTR_NEGEDGE,
        };
        status = gpio_config(&interrupt_config);
        if (status != ESP_OK) {
            ESP_LOGE(TAG, "configure interrupt GPIO failed: %s", esp_err_to_name(status));
            goto error;
        }
    }

    if (touch->config.rst_gpio_num != GPIO_NUM_NC) {
        const gpio_config_t reset_config = {
            .pin_bit_mask = BIT64(touch->config.rst_gpio_num),
            .mode = GPIO_MODE_OUTPUT,
            .pull_up_en = GPIO_PULLUP_DISABLE,
            .pull_down_en = GPIO_PULLDOWN_DISABLE,
            .intr_type = GPIO_INTR_DISABLE,
        };
        status = gpio_config(&reset_config);
        if (status != ESP_OK) {
            ESP_LOGE(TAG, "configure reset GPIO failed: %s", esp_err_to_name(status));
            goto error;
        }
    }

    status = cst92xx_reset(touch);
    if (status != ESP_OK) {
        ESP_LOGE(TAG, "reset failed: %s", esp_err_to_name(status));
        goto error;
    }
    status = cst92xx_read_identity(touch);
    if (status != ESP_OK) {
        ESP_LOGE(TAG, "read controller identity failed: %s", esp_err_to_name(status));
        goto error;
    }

    if (touch->config.interrupt_callback != NULL) {
        status = esp_lcd_touch_register_interrupt_callback(touch, touch->config.interrupt_callback);
        if (status != ESP_OK) {
            ESP_LOGE(TAG, "register initial interrupt callback failed: %s", esp_err_to_name(status));
            goto error;
        }
    }

    *out_touch = touch;
    return ESP_OK;

error:
    (void)cst92xx_delete(touch);
    return status;
}

static esp_err_t cst92xx_read_data(esp_lcd_touch_handle_t touch) {
    uint8_t report[CST92XX_REPORT_LENGTH] = {0};
    const esp_err_t read_status = cst92xx_read_register(touch, CST92XX_REPORT_REGISTER, report, sizeof(report));
    if (read_status != ESP_OK) {
        cst92xx_log_rejection(CST92XX_DIAG_READ, read_status, NULL);
        return read_status;
    }

    /*
     * ACK（向 D000 写入 0xAB）表示已读取报告，本身不代表松手事件。
     * 报告被消费后，寄存器可能回显上一次 ACK。再次确认这份回显时，
     * 以下时序可能导致真实松手报告丢失：
     *   1. 本次读取返回旧 ACK 回显，其中没有新的触点状态。
     *   2. 下一次 I2C 写入前，真实松手报告到达。
     *   3. 多余的 ACK 可能将这份尚未读取的松手报告确认掉。
     * 此时缓存仍保持按下状态，拖动结束或松手触发的保存动作可能不执行。
     * ACK 不携带报告序号，无法指定要确认的是哪一份报告。
     *
     * 因此，读到回显时直接返回成功，不重复 ACK，也不修改触点缓存。
     * 仅由后续真实报告更新触点状态，不通过超时伪造松手事件。
     * 其他驱动中相关的 ACK/触点状态问题（其修复方式与此处不同）：
     * https://github.com/esphome/esphome/issues/21010
     */
    if (report[0] == CST92XX_ACK_VALUE && report[6] == CST92XX_ACK_VALUE) {
        cst92xx_log_rejection(CST92XX_DIAG_NO_NEW_REPORT, ESP_OK, report);
        return ESP_OK;
    }

    // A fresh report must be acknowledged, including empty and malformed
    // reports, so the controller can detect the next touch frame.
    const uint8_t ack = CST92XX_ACK_VALUE;
    const esp_err_t ack_status = cst92xx_write_register(touch, CST92XX_REPORT_REGISTER, &ack, sizeof(ack));
    if (ack_status != ESP_OK) {
        cst92xx_log_rejection(CST92XX_DIAG_ACK, ack_status, report);
        return ack_status;
    }

    // An all-zero report is the controller's valid no-contact state. Other
    // non-empty reports must carry the frame marker before they are decoded.
    if (report[0] != 0U && (report[0] == CST92XX_ACK_VALUE || report[6] != CST92XX_ACK_VALUE)) {
        cst92xx_log_rejection(report[0] == CST92XX_ACK_VALUE ? CST92XX_DIAG_HEADER_ACK : CST92XX_DIAG_MISSING_MARKER,
                             ESP_ERR_INVALID_RESPONSE, report);
        return ESP_ERR_INVALID_RESPONSE;
    }

    uint8_t reported_points = report[0] == 0U ? 0U : report[5] & 0x7FU;
    if (reported_points > CST92XX_MAX_TOUCH_POINTS) {
        reported_points = CST92XX_MAX_TOUCH_POINTS;
    }

    esp_lcd_touch_point_data_t decoded[CST92XX_MAX_TOUCH_POINTS] = {0};
    uint8_t decoded_count = 0U;
    for (uint8_t index = 0U; index < reported_points; ++index) {
        const size_t offset = index == 0U ? 0U : (size_t)index * 5U + 2U;
        const uint8_t* point = &report[offset];
        const uint8_t event = point[0] & 0x0FU;
        if (event != 0x06U) {
            continue;
        }
        decoded[decoded_count].track_id = point[0] >> 4U;
        decoded[decoded_count].x = ((uint16_t)point[1] << 4U) | (point[3] >> 4U);
        decoded[decoded_count].y = ((uint16_t)point[2] << 4U) | (point[3] & 0x0FU);
        decoded[decoded_count].strength = 1U;
        ++decoded_count;
    }

    portENTER_CRITICAL(&touch->data.lock);
    touch->data.points = decoded_count;
    for (uint8_t index = 0U; index < decoded_count; ++index) {
        touch->data.coords[index] = decoded[index];
    }
    portEXIT_CRITICAL(&touch->data.lock);
    return ESP_OK;
}

static bool cst92xx_get_xy(esp_lcd_touch_handle_t touch, uint16_t* x, uint16_t* y, uint16_t* strength,
                           uint8_t* point_count, uint8_t max_point_count) {
    if (touch == NULL || x == NULL || y == NULL || point_count == NULL || max_point_count == 0U) {
        return false;
    }

    portENTER_CRITICAL(&touch->data.lock);
    *point_count = touch->data.points < max_point_count ? touch->data.points : max_point_count;
    for (uint8_t index = 0U; index < *point_count; ++index) {
        x[index] = touch->data.coords[index].x;
        y[index] = touch->data.coords[index].y;
        if (strength != NULL) {
            strength[index] = touch->data.coords[index].strength;
        }
    }
    portEXIT_CRITICAL(&touch->data.lock);
    return *point_count > 0U;
}

static esp_err_t cst92xx_get_track_id(esp_lcd_touch_handle_t touch, uint8_t* track_id, uint8_t point_count) {
    ESP_RETURN_ON_FALSE(touch != NULL && track_id != NULL, ESP_ERR_INVALID_ARG, TAG, "invalid track ID output");

    portENTER_CRITICAL(&touch->data.lock);
    const uint8_t count = touch->data.points < point_count ? touch->data.points : point_count;
    for (uint8_t index = 0U; index < count; ++index) {
        track_id[index] = touch->data.coords[index].track_id;
    }
    portEXIT_CRITICAL(&touch->data.lock);
    return count == point_count ? ESP_OK : ESP_ERR_INVALID_SIZE;
}

static esp_err_t cst92xx_delete(esp_lcd_touch_handle_t touch) {
    if (touch == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    if (touch->config.int_gpio_num != GPIO_NUM_NC) {
        if (touch->config.interrupt_callback != NULL) {
            (void)gpio_isr_handler_remove(touch->config.int_gpio_num);
            (void)gpio_intr_disable(touch->config.int_gpio_num);
        }
        (void)gpio_reset_pin(touch->config.int_gpio_num);
    }
    if (touch->config.rst_gpio_num != GPIO_NUM_NC) {
        (void)gpio_reset_pin(touch->config.rst_gpio_num);
    }
    free(touch);
    return ESP_OK;
}

static esp_err_t cst92xx_read_register(esp_lcd_touch_handle_t touch, uint16_t reg, uint8_t* data, size_t length) {
    ESP_RETURN_ON_FALSE(touch != NULL && data != NULL && length > 0U, ESP_ERR_INVALID_ARG, TAG,
                        "invalid register read");
    const int command = (int)(reg >> 8U);
    const uint8_t address_low = (uint8_t)reg;
    esp_err_t status = ESP_FAIL;
    for (uint32_t attempt = 0U; attempt < CST92XX_MAX_RETRIES; ++attempt) {
        status = esp_lcd_panel_io_tx_param(touch->io, command, &address_low, sizeof(address_low));
        if (status == ESP_OK) {
            status = esp_lcd_panel_io_rx_param(touch->io, -1, data, length);
        }
        if (status == ESP_OK) {
            return ESP_OK;
        }
        vTaskDelay(pdMS_TO_TICKS(1U));
    }
    return status;
}

static esp_err_t cst92xx_write_register(esp_lcd_touch_handle_t touch, uint16_t reg, const uint8_t* data,
                                        size_t length) {
    ESP_RETURN_ON_FALSE(touch != NULL && length <= 1U, ESP_ERR_INVALID_ARG, TAG, "invalid register write");
    const int command = (int)(reg >> 8U);
    uint8_t parameters[2] = {(uint8_t)reg, 0U};
    if (length == 1U) {
        ESP_RETURN_ON_FALSE(data != NULL, ESP_ERR_INVALID_ARG, TAG, "missing register payload");
        parameters[1] = data[0];
    }

    esp_err_t status = ESP_FAIL;
    for (uint32_t attempt = 0U; attempt < CST92XX_MAX_RETRIES; ++attempt) {
        status = esp_lcd_panel_io_tx_param(touch->io, command, parameters, length + 1U);
        if (status == ESP_OK) {
            return ESP_OK;
        }
        vTaskDelay(pdMS_TO_TICKS(1U));
    }
    return status;
}

static esp_err_t cst92xx_reset(esp_lcd_touch_handle_t touch) {
    if (touch->config.rst_gpio_num == GPIO_NUM_NC) {
        return ESP_OK;
    }
    const uint32_t active_level = touch->config.levels.reset;
    ESP_RETURN_ON_ERROR(gpio_set_level(touch->config.rst_gpio_num, active_level), TAG, "assert reset failed");
    vTaskDelay(pdMS_TO_TICKS(10U));
    ESP_RETURN_ON_ERROR(gpio_set_level(touch->config.rst_gpio_num, !active_level), TAG, "release reset failed");
    vTaskDelay(pdMS_TO_TICKS(100U));
    return ESP_OK;
}

static esp_err_t cst92xx_read_identity_register(esp_lcd_touch_handle_t touch, uint16_t reg,
                                               uint8_t data[4], uint32_t attempt) {
    const esp_err_t status = cst92xx_read_register(touch, reg, data, 4U);
    if (status != ESP_OK) {
        ESP_LOGE(TAG, "CST_ID_READ attempt=%lu reg=0x%04x status=%s raw_valid=0 raw=%02x%02x%02x%02x",
                 (unsigned long)attempt, reg, esp_err_to_name(status), data[0], data[1], data[2], data[3]);
    }
    return status;
}

static esp_err_t cst92xx_read_identity(esp_lcd_touch_handle_t touch) {
    // Enter the attribute/command page using the two-byte D1 01 sequence.
    ESP_RETURN_ON_ERROR(cst92xx_write_register(touch, CST92XX_COMMAND_MODE_REGISTER, NULL, 0U), TAG,
                        "enter command mode failed");
    vTaskDelay(pdMS_TO_TICKS(10U));

    uint8_t checkcode_raw[4] = {0}, resolution_raw[4] = {0};
    ESP_RETURN_ON_ERROR(cst92xx_read_identity_register(touch, CST92XX_CHECKCODE_REGISTER,
                                                       checkcode_raw, 1U), TAG, "read checkcode failed");
    ESP_RETURN_ON_ERROR(cst92xx_read_identity_register(touch, CST92XX_RESOLUTION_REGISTER,
                                                       resolution_raw, 1U), TAG, "read resolution failed");

    for (uint32_t attempt = 1U; attempt <= CST92XX_IDENTITY_MAX_ATTEMPTS; ++attempt) {
        uint8_t project_raw[4] = {0};
        // The captured transient recovers by repeating D204 itself. Revisiting
        // the other attribute registers can reproduce the invalid chip bytes.
        // Transport failures keep the existing register retries and error.
        ESP_RETURN_ON_ERROR(cst92xx_read_identity_register(touch, CST92XX_PROJECT_ID_REGISTER,
                                                           project_raw, attempt), TAG, "read project ID failed");
        // Keep successful register reads adjacent: logging between them can
        // change the first-read timing and hide a transient invalid identity.
        ESP_LOGI(TAG, "CST_ID_READ attempt=%lu status=%s raw_valid=1 checkcode_raw=%02x%02x%02x%02x "
                      "resolution_raw=%02x%02x%02x%02x project_raw=%02x%02x%02x%02x",
                 (unsigned long)attempt, esp_err_to_name(ESP_OK),
                 checkcode_raw[0], checkcode_raw[1], checkcode_raw[2], checkcode_raw[3],
                 resolution_raw[0], resolution_raw[1], resolution_raw[2], resolution_raw[3],
                 project_raw[0], project_raw[1], project_raw[2], project_raw[3]);
        const uint32_t checkcode = (uint32_t)checkcode_raw[0] | ((uint32_t)checkcode_raw[1] << 8U) |
                                  ((uint32_t)checkcode_raw[2] << 16U) | ((uint32_t)checkcode_raw[3] << 24U);
        const uint16_t resolution_x = (uint16_t)resolution_raw[0] | ((uint16_t)resolution_raw[1] << 8U);
        const uint16_t resolution_y = (uint16_t)resolution_raw[2] | ((uint16_t)resolution_raw[3] << 8U);
        const uint16_t project_id = (uint16_t)project_raw[0] | ((uint16_t)project_raw[1] << 8U);
        const uint16_t chip_id = (uint16_t)project_raw[2] | ((uint16_t)project_raw[3] << 8U);
        if (chip_id == CST9217_CHIP_ID || chip_id == CST9220_CHIP_ID) {
            if (attempt > 1U) {
                ESP_LOGW(TAG, "CST_ID_RECOVERED attempt=%lu chip=0x%04x", (unsigned long)attempt, chip_id);
            }
            ESP_LOGI(TAG, "%s ready: project=0x%04x resolution=%ux%u checkcode=0x%08lx",
                     chip_id == CST9220_CHIP_ID ? "CST9220" : "CST9217", project_id, resolution_x, resolution_y,
                     (unsigned long)checkcode);
            return ESP_OK;
        }
        ESP_LOGW(TAG, "CST_ID_INVALID attempt=%lu chip=0x%04x", (unsigned long)attempt, chip_id);
        if (attempt < CST92XX_IDENTITY_MAX_ATTEMPTS) {
            vTaskDelay(pdMS_TO_TICKS(10U));
        }
    }
    ESP_LOGE(TAG, "CST_ID_FAILED attempts=%u status=%s", CST92XX_IDENTITY_MAX_ATTEMPTS,
             esp_err_to_name(ESP_ERR_INVALID_RESPONSE));
    return ESP_ERR_INVALID_RESPONSE;
}
