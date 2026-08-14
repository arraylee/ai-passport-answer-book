#include "answer_book/app_policy.h"

bool ab_app_should_sample(ab_state_t state)
{
    return state == AB_STATE_LISTENING;
}

bool ab_app_should_render(
    uint32_t previous_revision,
    uint32_t revision,
    uint8_t previous_meter_bucket,
    uint8_t meter_bucket)
{
    return previous_revision != revision
        || previous_meter_bucket != meter_bucket;
}

bool ab_app_page_turn_ready(ab_session_view_t view)
{
    return view.state == AB_STATE_PAGE_TURN && view.answer_ready;
}

bool ab_app_should_sleep(
    uint64_t last_activity_ms,
    uint64_t now_ms,
    ab_state_t state)
{
    return state != AB_STATE_LISTENING
        && state != AB_STATE_PAGE_TURN
        && now_ms >= last_activity_ms
        && now_ms - last_activity_ms >= AB_SCREEN_TIMEOUT_MS;
}

bool ab_app_consume_wake_press(bool screen_awake, bool is_press)
{
    return !screen_awake && is_press;
}
