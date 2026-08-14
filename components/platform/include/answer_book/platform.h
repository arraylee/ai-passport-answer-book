#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef enum {
    AB_BUTTON_PRESS,
    AB_BUTTON_RELEASE,
} ab_button_action_t;

typedef struct {
    uint8_t index;
    ab_button_action_t action;
} ab_button_event_t;

bool ab_platform_init(void);
bool ab_platform_poll_button(ab_button_event_t *event);
bool ab_platform_microphone_ready(void);
bool ab_platform_microphone_read(int16_t *samples, size_t sample_count);
uint64_t ab_platform_now_ms(void);
uint32_t ab_platform_random(void);
bool ab_platform_lvgl_lock(int timeout_ms);
void ab_platform_lvgl_unlock(void);
void ab_platform_set_backlight(uint8_t percent);

