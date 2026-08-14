#include "answer_book/board.h"

#include <assert.h>
#include <stdio.h>

int main(void)
{
    const ab_board_t board = ab_board_default();
    assert(board.lcd_w == 240 && board.lcd_h == 320);
    assert(board.lcd_mosi == 9 && board.lcd_sclk == 8);
    assert(board.lcd_cs == 1 && board.lcd_dc == 20);
    assert(board.lcd_rst == -1 && board.lcd_bl == 21);
    assert(board.lcd_pclk_hz == 80000000u);
    assert(board.lcd_buffer_lines == 20);
    assert(board.btn_adc_channel == 0 && board.btn_wakeup_gpio == 0);
    assert(board.i2c_sda == 10 && board.i2c_scl == 7);
    assert(board.i2s_mclk == 6 && board.i2s_bclk == 5);
    assert(board.i2s_ws == 3 && board.i2s_dout == 2 && board.i2s_din == 4);
    assert(ab_board_display_buffer_pixels(&board) == 4800u);
    puts("board contract tests passed");
    return 0;
}
