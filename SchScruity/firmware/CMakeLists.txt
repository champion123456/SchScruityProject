cmake_minimum_required(VERSION 3.22)

option(HAP_ENABLE_MEMORY_DIAGNOSTICS
  "Enable memory snapshot example (owns the IDF allocation-failure hook)" OFF)

include("${CMAKE_CURRENT_LIST_DIR}/cmake/FirmwareBuild.cmake")
firmware_build_prepare()

# 默认芯片与工程内置的 SDK 匹配。
if(NOT DEFINED IDF_TARGET)
  set(IDF_TARGET "esp32s3" CACHE STRING "ESP-IDF 目标芯片")
endif()

# 工程自带可直接消费的二进制 SDK；这里提前检查目录形态，
# 避免缺包时直到链接阶段才得到难以理解的错误。
set(SDK_COMPONENT_ROOT
    "${CMAKE_CURRENT_LIST_DIR}/components/hap_esp32_sdk")
if(NOT IS_DIRECTORY "${SDK_COMPONENT_ROOT}" OR
   NOT EXISTS "${SDK_COMPONENT_ROOT}/lib/libhap.a")
  message(FATAL_ERROR "ESP32 SDK component is missing")
endif()

# ESP-IDF 要求先加载 project.cmake，再声明固件工程。
# MINIMAL_BUILD 让新工程只编译 main 及其实际依赖。
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
idf_build_set_property(MINIMAL_BUILD ON)
project(hap_firmware)

# If CST92xx is selected, require the bundled patched source under its original
# registry identity. Reject any other selected project/extra/managed copy
# before it can silently shadow the fix.
idf_build_get_property(firmware_components BUILD_COMPONENTS)
foreach(touch_component IN ITEMS
    esp_lcd_touch_cst92xx 78__esp_lcd_touch_cst92xx)
  if(touch_component IN_LIST firmware_components)
    idf_component_get_property(touch_component_dir "${touch_component}" COMPONENT_DIR)
    file(REAL_PATH "${touch_component_dir}" touch_component_dir)
    file(REAL_PATH "${CMAKE_CURRENT_LIST_DIR}/optional_components/78__esp_lcd_touch_cst92xx"
         bundled_touch_component_dir)
    if(NOT touch_component STREQUAL "78__esp_lcd_touch_cst92xx" OR
       NOT touch_component_dir STREQUAL bundled_touch_component_dir)
      message(FATAL_ERROR
        "CST92xx must use 78/esp_lcd_touch_cst92xx with override_path: "
        "../optional_components/78__esp_lcd_touch_cst92xx in main/idf_component.yml. "
        "Remove other CST92xx copies from components/ and EXTRA_COMPONENT_DIRS, "
        "then run idf.py reconfigure.")
    endif()
  endif()
endforeach()
