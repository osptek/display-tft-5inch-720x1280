# For more information about build system see
# https://docs.espressif.com/projects/esp-idf/en/latest/api-guides/build-system.html
# The following five lines of boilerplate have to be in your project's
# CMakeLists in this exact order for cmake to work correctly
cmake_minimum_required(VERSION 3.16)

set(SUPPORTED_TARGETS esp32p4)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(esp32p4-idf6_jd9365-mipi-720x1280_esp-gsp_coffee-machine)

if(NOT IDF_TARGET STREQUAL "esp32p4")
    message(FATAL_ERROR "This project only supports ESP32-P4 (MIPI-DSI JD9365)")
endif()
