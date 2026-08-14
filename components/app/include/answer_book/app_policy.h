#pragma once

#include "answer_book/session.h"

#include <stdbool.h>
#include <stdint.h>

bool ab_app_should_sample(ab_state_t state);
bool ab_app_should_render(
    uint32_t previous_revision,
    uint32_t revision,
    uint8_t previous_meter_bucket,
    uint8_t meter_bucket);
bool ab_app_page_turn_ready(ab_session_view_t view);

