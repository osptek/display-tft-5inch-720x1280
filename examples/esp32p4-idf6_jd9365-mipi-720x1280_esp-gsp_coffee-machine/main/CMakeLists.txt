idf_component_register(SRCS "app_main.c" "coffee_ui.c"
                       INCLUDE_DIRS "."
                       PRIV_REQUIRES esp-gsp esp_lcd hw_init)

# gsp_add_bundle() 在构建期用 gspc 编译场景 JSON，把 bundle 内嵌到固件
# （bundle_start/bundle_end），并生成 bundle_gsp.h 等头文件到本组件的
# include 路径中，不需要手工生成产物。
#
# scenes/coffee.json 按 1280x720 横屏编写。JD9365 原生 720x1280 竖屏，
# 只有显示旋转 90/270 时逻辑分辨率才转置成 1280x720。
if(NOT CONFIG_EXAMPLE_DISPLAY_ROTATION_90 AND NOT CONFIG_EXAMPLE_DISPLAY_ROTATION_270)
    message(FATAL_ERROR
        "scenes/coffee.json is authored for the 1280x720 landscape layout; "
        "select Example HW Init -> Display rotation = 90 or 270 "
        "(the native 720x1280 panel is portrait)")
endif()

gsp_add_bundle(${COMPONENT_LIB}
    SCENES ../scenes/coffee.json
    PIXEL_FORMAT rgb565)
