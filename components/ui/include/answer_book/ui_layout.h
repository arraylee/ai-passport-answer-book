#pragma once

#include "answer_book/session.h"

#include <stdint.h>

typedef struct {
    int16_t x;
    int16_t y;
    int16_t w;
    int16_t h;
} ab_ui_rect_t;

typedef struct {
    ab_ui_rect_t title;
    ab_ui_rect_t prompt;
    ab_ui_rect_t answer;
    ab_ui_rect_t error;
} ab_ui_layout_t;

typedef struct {
    uint16_t core_height;
    uint16_t halo_diameter;
    uint8_t halo_opacity;
} ab_ui_mic_effect_t;

ab_ui_layout_t ab_ui_layout(void);
const char *ab_ui_prompt_for_state(ab_state_t state);
ab_ui_mic_effect_t ab_ui_mic_effect(uint16_t meter_units);
