/*
 * SPDX-License-Identifier: MIT
 * Copyright 2026 MicroPixel contributors
 */

#pragma once

#include "esp_lcd_touch.h"

#ifdef __cplusplus
extern "C" {
#endif

#define ESP_LCD_TOUCH_IO_I2C_CST92XX_ADDRESS 0x5A
#define ESP_LCD_TOUCH_CST92XX_MAX_POINTS 2U

/**
 * Default I2C panel IO configuration for CST9217/CST9220.
 */
#define ESP_LCD_TOUCH_IO_I2C_CST92XX_CONFIG()             \
    {                                                     \
        .scl_speed_hz = 400000,                           \
        .dev_addr = ESP_LCD_TOUCH_IO_I2C_CST92XX_ADDRESS, \
        .control_phase_bytes = 1,                         \
        .dc_bit_offset = 0,                               \
        .lcd_cmd_bits = 8,                                \
        .lcd_param_bits = 8,                              \
        .flags =                                          \
            {                                             \
                .disable_control_phase = 1,               \
            },                                            \
    }

/**
 * Create a CST9217/CST9220 touch controller on an ESP LCD I2C panel IO.
 *
 * The returned handle implements the standard esp_lcd_touch interface. Touch
 * report acknowledgement is owned by this driver so callers cannot
 * accidentally leave the controller waiting for the next-frame ACK.
 */
esp_err_t esp_lcd_touch_new_i2c_cst92xx(const esp_lcd_panel_io_handle_t io, const esp_lcd_touch_config_t* config,
                                        esp_lcd_touch_handle_t* out_touch);

#ifdef __cplusplus
}
#endif
