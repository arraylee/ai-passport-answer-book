#include "answer_book/app_policy.h"

#include <assert.h>
#include <stdio.h>

extern bool ab_app_should_sleep(
    uint64_t last_activity_ms,
    uint64_t now_ms,
    ab_state_t state);
extern bool ab_app_consume_wake_press(bool screen_awake, bool is_press);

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
    assert(!ab_app_should_sleep(1000, 60999, AB_STATE_IDLE));
    assert(ab_app_should_sleep(1000, 61000, AB_STATE_IDLE));
    assert(!ab_app_should_sleep(1000, 90000, AB_STATE_LISTENING));
    assert(ab_app_consume_wake_press(false, true));
    assert(!ab_app_consume_wake_press(true, true));
    assert(!ab_app_consume_wake_press(false, false));
    puts("app policy tests passed");
    return 0;
}
