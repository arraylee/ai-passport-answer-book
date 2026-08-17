idf_component_register(
    SRCS
        "src/ui.c"
        "src/ui_layout.c"
    INCLUDE_DIRS
        "include"
    REQUIRES assets core lvgl)
