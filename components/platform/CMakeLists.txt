idf_component_register(
    SRCS
        "src/board.c"
        "src/button_adc.c"
        "src/display_st7789.c"
        "src/lvgl_setup.c"
        "src/microphone_es8311.c"
        "src/platform.c"
    INCLUDE_DIRS "include"
    REQUIRES driver esp_lcd
    PRIV_REQUIRES
        esp_adc esp_codec_dev esp_driver_i2c esp_driver_i2s esp_hw_support
        esp_timer esp_lvgl_port lvgl)
