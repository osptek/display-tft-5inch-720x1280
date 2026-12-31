# ESP32-P4 + JD9365 (MIPI-DSI 720x1280) + CHSC5432 · ESP-GSP

ESP32-P4（ESP-IDF 6.1.1）MIPI-DSI 屏的 ESP-GSP UI 工程，由 LVGL 9 版本移植而来：
UI 不再用 LVGL 运行时 + C 代码逐控件搭建，而是写在 `scenes/main.json` 里，
构建时由 `gspc` 编译成 `.gspb` bundle 内嵌进固件，应用代码只调用生成的类型化 API。

## 目录结构

```
main/
  main.c                  启动面板/触摸、启动 bundle、用生成的 API 驱动 UI
  CMakeLists.txt          gsp_add_bundle() 编译 scenes/main.json 并生成 bundle_gsp.h
  idf_component.yml       espressif/esp-gsp ==1.12.2
scenes/main.json          720x1280 场景（卡片、进度条、开关、状态标签）
fonts/DejaVuSans.ttf      场景字体（gspc 在构建期烘焙进 bundle）
components/
  hw_init/                JD9365 MIPI-DSI 初始化（→ esp_display_present_target_config_t）
                          + CHSC5432 I2C 触摸初始化
  esp_lcd_touch_chsc5432/ CHSC5432 触摸驱动（沿用）
partitions.csv            factory 8M / storage 7M
sdkconfig.defaults        非 LVGL 的最小配置（主任务栈 20 KiB 等）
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

## 不接硬件预览场景

```sh
python -m gsp.execute --version 0.13.0 gspc pack scenes/main.json --deployable -o /tmp/main.gspb
python -m gsp.execute --version 1.12.2 sim --bundle /tmp/main.gspb
```

加 `--headless --frames 3 --dump out.ppm` 可无界面截帧。

## 改 UI / 改逻辑

- 改界面：编辑 `scenes/main.json`，给要操作的控件设置稳定的 `name`
  （`load`、`power`、`status`），带 `callback` 的控件会生成 `gsp_main_event_is_*()`。
  重新 build 后在 `build/esp-idf/main/gsp_gen_bundle/bundle_gsp.h`（及 `scene0/`）
  查看生成的函数，例如 `gsp_main_load_set_value()`、`gsp_main_status_set_text()`、
  `gsp_main_power_get_checked()`、`gsp_main_power_set_checked()`。
- 动态文本标签需要 `bind` 才会生成 `set_text`，并提供 `font_charset`
  覆盖运行时可能出现的字符。
- 显示方向：`idf.py menuconfig` → Example HW Init → Display rotation。
  `scenes/main.json` 按 720x1280 竖屏编写，选 90/270 会被 `main/CMakeLists.txt`
  拦截，需要另做 1280x720 场景。触摸坐标由 ESP-GSP 按同一旋转自动映射。
- 帧缓冲数量：Example HW Init → Native LCD frame buffers（3=默认 AUTO，2=省 1 帧 PSRAM）。
