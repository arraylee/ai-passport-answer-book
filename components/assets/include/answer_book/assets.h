#pragma once

#include "answer_book/resource_pack.h"

#include <stdbool.h>
#include <stdint.h>

bool ab_assets_init(void);
bool ab_assets_ready(void);
bool ab_assets_get(
    ab_resource_type_t resource_type,
    uint16_t resource_id,
    ab_resource_view_t *view);
