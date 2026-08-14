#include "answer_book/app_policy.h"

#include <assert.h>
#include <stdio.h>

int main(void)
{
    assert(!ab_app_should_sample(AB_STATE_IDLE));
    assert(ab_app_should_sample(AB_STATE_LISTENING));
    assert(!ab_app_should_sample(AB_STATE_PAGE_TURN));
    assert(ab_app_should_render(4, 5, 3, 3));
    assert(ab_app_should_render(5, 5, 3, 4));
    assert(!ab_app_should_render(5, 5, 4, 4));
    assert(!ab_app_page_turn_ready((ab_session_view_t){
        .state = AB_STATE_PAGE_TURN,
        .answer_ready = false,
    }));
    assert(ab_app_page_turn_ready((ab_session_view_t){
        .state = AB_STATE_PAGE_TURN,
        .answer_ready = true,
    }));
    puts("app policy tests passed");
    return 0;
}
