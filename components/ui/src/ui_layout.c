#include "answer_book/ui_layout.h"

ab_ui_rect_t ab_ui_answer_frame(void)
{
    return (ab_ui_rect_t){ .x = 40, .y = 116, .w = 160, .h = 104 };
}

ab_ui_mic_effect_t ab_ui_mic_effect(uint16_t meter_units)
{
    if (meter_units > 1000) meter_units = 1000;
    return (ab_ui_mic_effect_t){
        .core_height = (uint16_t)(34 + meter_units * 24u / 1000u),
        .halo_diameter = (uint16_t)(82 + meter_units * 62u / 1000u),
        .halo_opacity = (uint8_t)(52 + meter_units * 168u / 1000u),
    };
}
