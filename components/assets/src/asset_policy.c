#include "answer_book/asset_policy.h"


ab_asset_install_decision_t ab_asset_install_decision(
    const ab_resource_pack_t *seed,
    const ab_resource_pack_t *installed)
{
    if (seed == NULL) {
        return installed == NULL ? AB_ASSET_UNAVAILABLE : AB_ASSET_USE_INSTALLED;
    }
    if (installed == NULL) return AB_ASSET_INSTALL_SEED;
    const bool matches = seed->total_size == installed->total_size
        && seed->entry_count == installed->entry_count
        && seed->index_crc == installed->index_crc
        && seed->data_crc == installed->data_crc;
    return matches ? AB_ASSET_USE_INSTALLED : AB_ASSET_INSTALL_SEED;
}
