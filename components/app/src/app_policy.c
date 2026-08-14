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
