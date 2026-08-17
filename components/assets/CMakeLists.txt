idf_component_register(
    SRCS
        "src/resource_pack.c"
        "src/asset_policy.c"
        "src/assets_idf.c"
    INCLUDE_DIRS "include"
    PRIV_REQUIRES app_update esp_rom heap spi_flash)
