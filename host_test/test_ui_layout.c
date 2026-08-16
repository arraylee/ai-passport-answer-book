#include "answer_book/ui_layout.h"

#include <assert.h>
#include <stdio.h>

static void assert_inside(ab_ui_rect_t rect)
{
    assert(rect.x >= 0 && rect.y >= 0);
    assert(rect.w > 0 && rect.h > 0);
    assert(rect.x + rect.w <= 240);
    assert(rect.y + rect.h <= 320);
}

int main(void)
{
    const ab_ui_rect_t answer = ab_ui_answer_frame();
    assert_inside(answer);
    assert(answer.x == 40);
    assert(answer.y == 116);
    assert(answer.w == 160);
    assert(answer.h == 104);
    puts("UI layout tests passed");
    return 0;
}
