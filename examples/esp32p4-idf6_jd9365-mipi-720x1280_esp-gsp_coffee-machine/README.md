# ESP32-P4 + JD9365 (MIPI-DSI 720x1280 横屏) + CHSC5432 · ESP-GSP 咖啡机

ESP32-P4（ESP-IDF 6.1.1）MIPI-DSI 屏的 ESP-GSP UI 工程。面板是 720x1280 竖屏，
本工程把显示旋转 90°（presenter 用 PPA 旋转），逻辑分辨率变成 **1280x720 横屏**。

UI 是 ESP-GSP 官方场景示例
[`coffee_machine`](https://github.com/espressif/esp-gsp/tree/master/examples/scenarios/coffee_machine)
（ATELIER 咖啡机）按 1280x720 重新排版的版本：Collection / Recipe / Preparation /
Explore 四页 PageFlow、配方滑杆、Supply Drawer，全部写在 `scenes/coffee.json` 里，
构建时由 `gspc` 编译成 `.gspb` bundle 内嵌进固件，应用代码只调用生成的类型化 API。

## 目录结构

```
main/
  app_main.c              启动面板/触摸、启动 bundle、把生成的 API 交给 coffee_ui
  coffee_ui.c/.h          咖啡机业务逻辑（沿用上游 coffee_machine/main/coffee_ui.c）
  CMakeLists.txt          gsp_add_bundle() 编译 scenes/coffee.json 并生成 bundle_gsp.h
  idf_component.yml       espressif/esp-gsp ==1.12.2
scenes/coffee.json        1280x720 横屏场景（4 页 PageFlow + 抽屉）
scenes/assets/*.png       咖啡杯/冲泡素材（上游 examples 资源包）
fonts/Ubuntu-L.ttf        场景字体（标题）/ Ubuntu-R.ttf（正文），构建期烘焙进 bundle
components/
  hw_init/                JD9365 MIPI-DSI 初始化（→ esp_display_present_target_config_t）
                          + CHSC5432 I2C 触摸初始化 + 旋转/帧缓冲 Kconfig
  esp_lcd_touch_chsc5432/ CHSC5432 触摸驱动（沿用）
partitions.csv            factory 8M / storage 7M
sdkconfig.defaults        非 LVGL 的最小配置（主任务栈 20 KiB、旋转 90°、命令队列 128 等）
```

## 构建

```sh
source ~/.espressif/v6.1.1/esp-idf/export.sh
idf.py set-target esp32p4      # 首次或改 sdkconfig.defaults 后
idf.py build
idf.py -p /dev/ttyACM0 flash monitor
```

依赖的组件（esp-gsp 1.12.2、esp_display_present、esp_lcd_jd9365、freetype 等）
由组件管理器下载到 `managed_components/`；`gspc`（0.13.0）由 `esp-gsp-tools`
下载并缓存在 `~/.espressif/esp-gsp-tools/`，离线可用。

## 横屏方向

- `sdkconfig.defaults` 默认 `CONFIG_EXAMPLE_DISPLAY_ROTATION_90=y`
  （`idf.py menuconfig` → Example HW Init → Display rotation）。
- 屏上画面上下颠倒时改成 270：JD9365 原生 720x1280 竖屏，只有 90/270 才会
  把逻辑画面转置成 1280x720；选 0/180 会被 `main/CMakeLists.txt` 拦截
  （`scenes/coffee.json` 按 1280x720 编写）。
- 触摸：CHSC5432 仍按原始 720x1280 坐标上报，ESP-GSP 按同一个旋转把触摸点
  映射回逻辑坐标，所以触摸配置不需要改。
- 帧缓冲数量：Example HW Init → Native LCD frame buffers（3 = 默认 AUTO，
  2 = 省 1 帧 PSRAM）。

## 不接硬件预览场景

在工程根目录执行（`gspc` 以场景 JSON 所在目录解析字体/图片的相对路径）：

```sh
python -m gsp.execute --version 0.13.0 gspc pack scenes/coffee.json --deployable -o /tmp/coffee.gspb
python -m gsp.execute --version 1.12.2 sim --bundle /tmp/coffee.gspb
```

加 `--headless --frames 3 --dump out.png --dump-format png` 可无界面截帧，
`--drag 1000 360 80 360` 可以左右翻页看 Recipe / Preparation / Explore。
模拟器里没有应用回调，按钮/抽屉需要真机或 PC backend（上游 `pc/`）才响应。

## 改 UI / 改逻辑

- 改界面：编辑 `scenes/coffee.json`，控件用稳定的 `name`（`journey`、`amount_slider`、
  `primary`、`supply_panel` 等），带 `callback` 的控件会生成 `gsp_coffee_event_is_*()`。
  重新 build 后在 `build/esp-idf/main/gsp_gen_bundle/bundle_gsp.h`（及 `scene0/`）
  查看生成的函数，例如 `gsp_coffee_amount_slider_set_value()`、
  `gsp_coffee_collection_drink_set_text()`、`esp_gsp_page_flow_set_page()`。
- 动态文本标签需要 `bind` 才会生成 `set_text`，并提供 `font_charset`
  覆盖运行时可能出现的字符。
- 场景相对 800x480 上游版本的改动：横坐标 ×1.6、纵坐标/字号/圆角 ×1.5，让 4 页
  1280x720 视口铺满屏幕；`brew_ring` 圆弧改成 420x420 的正圆（非等比缩放会把它
  压成椭圆）。上游 3 个「label 没有 fg_color」的 warning 和 1 个右对齐
  `explore_footer` 的 informational 裁剪提示保持原样，画面正常。
- 应用逻辑：`main/coffee_ui.c` 与上游一致（1000 ms 冲泡计时 + 50 ms 抽屉/翻页轮询）。
  没有触摸时（CHSC5432 没响应）自动打开 showcase 轮播四页，方便无触摸板验证。
  `record_at()` 会在第一次失败时打印出错的控件/调用名，方便定位。

## 命令队列深度（重要）

`coffee_ui.c` 每次刷新（prepare 首帧、每次点击事件、每次 1 s 计时）会连续下发
约 60 条 UI 命令。ESP-GSP 1.12 的 setter 是「进命令队列 → 渲染任务再提交」的
异步模型，队列默认只有 `CONFIG_ESP_GSP_QUEUE_DEPTH=24`，会直接返回
`ESP_ERR_TIMEOUT`（0x107），表现为 `app_main.c` 里 `initialized` 检查失败重启：
`initialized: ESP_ERR_TIMEOUT`。

因此 `sdkconfig.defaults` 里设为 `CONFIG_ESP_GSP_QUEUE_DEPTH=128`
（`idf.py menuconfig` → ESP-GSP → Runtime cadence and command queue），
可容纳两轮突发命令。若自行增加每次刷新的控件数量，同步调大该值（上限 128）。

