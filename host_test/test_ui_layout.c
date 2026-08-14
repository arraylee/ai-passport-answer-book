#include "answer_book/ui_layout.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void assert_inside(ab_ui_rect_t rect)
{
    assert(rect.x >= 0 && rect.y >= 0);
    assert(rect.w > 0 && rect.h > 0);
    assert(rect.x + rect.w <= 240);
    assert(rect.y + rect.h <= 320);
}

int main(void)
{
    const ab_ui_layout_t layout = ab_ui_layout();
    assert_inside(layout.title);
    assert_inside(layout.prompt);
    assert_inside(layout.meter);
    assert_inside(layout.progress);
    assert_inside(layout.answer);
    assert_inside(layout.error);
    assert(layout.meter_bar_count == 9);
    assert(strcmp(ab_ui_prompt_for_state(AB_STATE_IDLE), "按住右侧任意按键") == 0);
    assert(strcmp(ab_ui_prompt_for_state(AB_STATE_ANSWER), "按住右侧任意按键") == 0);
    assert(strcmp(ab_ui_prompt_for_state(AB_STATE_LISTENING), "请继续按住，不要松开") == 0);
    puts("UI layout tests passed");
    return 0;
}
