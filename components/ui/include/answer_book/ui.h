#pragma once

#include "answer_book/session.h"

#include <stdbool.h>
#include <stdint.h>

bool ab_ui_init(void);
void ab_ui_render(
    ab_session_view_t session,
    uint16_t meter_units,
    const char *answer,
    uint64_t now_ms);

