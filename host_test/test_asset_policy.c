#include "answer_book/asset_policy.h"

#include <assert.h>


static ab_resource_pack_t pack(size_t size, uint32_t index_crc, uint32_t data_crc)
{
    return (ab_resource_pack_t){
        .total_size = size,
        .entry_count = 30,
        .index_crc = index_crc,
        .data_crc = data_crc,
    };
}

int main(void)
{
    const ab_resource_pack_t seed = pack(1123000, 11, 22);
    const ab_resource_pack_t matching = pack(1123000, 11, 22);
    const ab_resource_pack_t different = pack(1123000, 11, 23);

    assert(ab_asset_install_decision(&seed, &matching) == AB_ASSET_USE_INSTALLED);
    assert(ab_asset_install_decision(&seed, &different) == AB_ASSET_INSTALL_SEED);
    assert(ab_asset_install_decision(&seed, NULL) == AB_ASSET_INSTALL_SEED);
    assert(ab_asset_install_decision(NULL, &matching) == AB_ASSET_USE_INSTALLED);
    assert(ab_asset_install_decision(NULL, NULL) == AB_ASSET_UNAVAILABLE);
    return 0;
}
