#pragma once

#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint16_t lcd_w;
    uint16_t lcd_h;
    int lcd_mosi;
    int lcd_sclk;
    int lcd_cs;
    int lcd_dc;
    int lcd_rst;
    int lcd_bl;
    uint32_t lcd_pclk_hz;
    uint8_t lcd_buffer_lines;
    int btn_adc_channel;
    int btn_wakeup_gpio;
    int i2c_sda;
    int i2c_scl;
    int i2s_mclk;
    int i2s_bclk;
    int i2s_ws;
    int i2s_dout;
    int i2s_din;
    int pa_ctrl;
} ab_board_t;

ab_board_t ab_board_default(void);
size_t ab_board_display_buffer_pixels(const ab_board_t *board);

