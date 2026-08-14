idf_component_register(
    SRCS
        "${CMAKE_BINARY_DIR}/generated/visual/ui_assets.c"
        "src/ui.c"
        "src/ui_layout.c"
        "src/lv_font_cn_16.c"
    INCLUDE_DIRS
        "include"
        "${CMAKE_BINARY_DIR}/generated/visual"
    REQUIRES core lvgl)
