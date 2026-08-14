#include "answer_book/ui_layout.h"

ab_ui_layout_t ab_ui_layout(void)
{
    return (ab_ui_layout_t){
        .title = { .x = 16, .y = 20, .w = 208, .h = 44 },
        .prompt = { .x = 24, .y = 282, .w = 192, .h = 24 },
        .meter = { .x = 44, .y = 235, .w = 152, .h = 34 },
        .progress = { .x = 44, .y = 273, .w = 152, .h = 4 },
        .answer = { .x = 48, .y = 130, .w = 144, .h = 78 },
        .error = { .x = 48, .y = 165, .w = 144, .h = 52 },
        .meter_bar_count = 9,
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
