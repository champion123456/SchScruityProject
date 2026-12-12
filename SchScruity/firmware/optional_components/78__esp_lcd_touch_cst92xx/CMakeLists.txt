idf_component_register(
    SRCS "esp_lcd_touch_cst92xx.c"
    INCLUDE_DIRS "include"
    REQUIRES esp_lcd
    PRIV_REQUIRES driver
)
