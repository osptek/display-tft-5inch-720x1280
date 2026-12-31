idf_component_register(SRCS "main.c"
                       INCLUDE_DIRS "."
                       PRIV_REQUIRES esp-gsp esp_timer esp_lcd hw_init)

# gsp_add_bundle() 在构建期用 gspc 编译场景 JSON，把 bundle 内嵌到固件
# （bundle_start/bundle_end），并生成 bundle_gsp.h 等头文件到本组件的
# include 路径中，不需要手工生成产物。
if(CONFIG_EXAMPLE_DISPLAY_ROTATION_90 OR CONFIG_EXAMPLE_DISPLAY_ROTATION_270)
    message(FATAL_ERROR
        "scenes/main.json is authored for the native 720x1280 portrait panel; "
        "use EXAMPLE_DISPLAY_ROTATION_0/180 or provide a 1280x720 scene")
endif()

gsp_add_bundle(${COMPONENT_LIB}
    SCENES ../scenes/main.json
    PIXEL_FORMAT rgb565)
