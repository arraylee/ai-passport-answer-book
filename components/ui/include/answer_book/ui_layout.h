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
    uint16_t core_height;
    uint16_t halo_diameter;
    uint8_t halo_opacity;
} ab_ui_mic_effect_t;

ab_ui_rect_t ab_ui_answer_frame(void);
ab_ui_mic_effect_t ab_ui_mic_effect(uint16_t meter_units);
