#pragma once

#include "answer_book/board.h"
#include "answer_book/platform.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

bool ab_display_init(const ab_board_t *board);
void *ab_display_panel_handle(void);
void *ab_display_io_handle(void);
void ab_display_set_backlight(uint8_t percent);

bool ab_lvgl_init(const ab_board_t *board);
bool ab_lvgl_lock(int timeout_ms);
void ab_lvgl_unlock(void);

bool ab_button_init(const ab_board_t *board);
bool ab_button_poll(ab_button_event_t *event);

bool ab_microphone_init(const ab_board_t *board);
bool ab_microphone_read(int16_t *samples, size_t sample_count);

