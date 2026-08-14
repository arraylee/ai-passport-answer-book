#include "platform_internal.h"

#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lvgl_port.h"
#include "lvgl.h"

static lv_display_t *s_display;

bool ab_lvgl_init(const ab_board_t *board)
{
    if (board == NULL || ab_display_panel_handle() == NULL
        || ab_display_io_handle() == NULL) {
        return false;
    }
    const lvgl_port_cfg_t port_config = ESP_LVGL_PORT_INIT_CONFIG();
    if (lvgl_port_init(&port_config) != ESP_OK) return false;
    const lvgl_port_display_cfg_t display_config = {
        .panel_handle = (esp_lcd_panel_handle_t)ab_display_panel_handle(),
        .io_handle = (esp_lcd_panel_io_handle_t)ab_display_io_handle(),
        .buffer_size = ab_board_display_buffer_pixels(board),
        .double_buffer = false,
        .hres = board->lcd_w,
        .vres = board->lcd_h,
        .rotation = {
            .swap_xy = false,
            .mirror_x = false,
            .mirror_y = false,
        },
        .flags = {
            .buff_dma = true,
            .swap_bytes = true,
        },
    };
    s_display = lvgl_port_add_disp(&display_config);
    return s_display != NULL;
}

bool ab_lvgl_lock(int timeout_ms)
{
    return s_display != NULL && lvgl_port_lock(timeout_ms);
}

void ab_lvgl_unlock(void) { lvgl_port_unlock(); }

