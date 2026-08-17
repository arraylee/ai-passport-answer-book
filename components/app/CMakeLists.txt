idf_component_register(
    SRCS
        "src/app.c"
        "src/app_policy.c"
    INCLUDE_DIRS "include"
    REQUIRES assets core platform ui)
