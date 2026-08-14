#include "answer_book/ui_layout.h"

ab_ui_layout_t ab_ui_layout(void)
{
    return (ab_ui_layout_t){
        .title = { .x = 16, .y = 20, .w = 208, .h = 44 },
        .prompt = { .x = 24, .y = 282, .w = 192, .h = 24 },
        .answer = { .x = 40, .y = 116, .w = 160, .h = 104 },
        .error = { .x = 48, .y = 165, .w = 144, .h = 52 },
    };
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

const char *ab_ui_prompt_for_state(ab_state_t state)
{
    switch (state) {
        case AB_STATE_IDLE:
        case AB_STATE_ANSWER:
            return "按住右侧任意按键";
        case AB_STATE_LISTENING:
            return "请继续按住，不要松开";
        case AB_STATE_TOO_SHORT:
            return "请按住重试";
        case AB_STATE_MIC_ERROR:
            return "请重新尝试";
        case AB_STATE_PAGE_TURN:
            return "答案正在显现";
        default:
            return "";
    }
}
