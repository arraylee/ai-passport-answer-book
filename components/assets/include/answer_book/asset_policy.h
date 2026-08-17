#pragma once

#include "answer_book/resource_pack.h"

typedef enum {
    AB_ASSET_USE_INSTALLED,
    AB_ASSET_INSTALL_SEED,
    AB_ASSET_UNAVAILABLE,
} ab_asset_install_decision_t;

ab_asset_install_decision_t ab_asset_install_decision(
    const ab_resource_pack_t *seed,
    const ab_resource_pack_t *installed);
