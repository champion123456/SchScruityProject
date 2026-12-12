if(NOT COMMAND idf_component_register OR NOT COMMAND add_prebuilt_library)
  message(FATAL_ERROR "hap_esp32_sdk must be loaded by ESP-IDF")
endif()

idf_component_register(
  INCLUDE_DIRS "include"
  PRIV_REQUIRES cxx esp_driver_gpio esp_driver_i2c esp_driver_i2s esp_event esp_http_server esp_hw_support esp_netif esp_system esp_timer esp_wifi esp-tls freertos heap log mbedtls nvs_flash pthread esp_driver_uart esp_driver_spi esp_lcd esp_psram tcp_transport
  REQUIRED_IDF_TARGETS esp32s3
)

if(CMAKE_BUILD_EARLY_EXPANSION)
  return()
endif()

idf_build_get_property(hap_sdk_consumer_idf_version IDF_VER)
if(NOT hap_sdk_consumer_idf_version STREQUAL "v6.0.2")
  message(FATAL_ERROR
    "hap_esp32_sdk requires ESP-IDF v6.0.2; got ${hap_sdk_consumer_idf_version}")
endif()
if(NOT CMAKE_C_COMPILER_ID STREQUAL "GNU" OR
   NOT CMAKE_C_COMPILER_VERSION VERSION_EQUAL "15.2.0")
  message(FATAL_ERROR
    "hap_esp32_sdk requires GNU 15.2.0; got ${CMAKE_C_COMPILER_ID} ${CMAKE_C_COMPILER_VERSION}")
endif()

if(NOT CONFIG_FREERTOS_HZ EQUAL 1000)
  message(FATAL_ERROR "hap_esp32_sdk requires CONFIG_FREERTOS_HZ=1000")
endif()

idf_build_get_property(hap_sdk_consumer_build_components BUILD_COMPONENTS)
set(hap_sdk_selected_optional_requires)
foreach(hap_sdk_optional_require IN ITEMS espressif__esp_schedule bt espressif__button espressif__esp32-camera espressif__esp_lcd_touch espressif__esp-sr)
  if(hap_sdk_optional_require IN_LIST hap_sdk_consumer_build_components)
    list(APPEND hap_sdk_selected_optional_requires "${hap_sdk_optional_require}")
  endif()
endforeach()

if(espressif__esp_schedule IN_LIST hap_sdk_consumer_build_components)
  if(CONFIG_FREERTOS_TIMER_TASK_STACK_DEPTH LESS 3072)
    message(FATAL_ERROR "esp_schedule requires Timer Task stack >=3072 bytes")
  endif()
  if((CONFIG_ESP_SCHEDULE_ENABLE_DAYLIGHT AND NOT 1) OR (NOT CONFIG_ESP_SCHEDULE_ENABLE_DAYLIGHT AND 1))
    message(FATAL_ERROR "esp_schedule DAYLIGHT configuration must match SDK ABI")
  endif()
endif()
add_prebuilt_library(
  hap_esp32_sdk_binary
  "${CMAKE_CURRENT_LIST_DIR}/lib/libhap.a"
  PRIV_REQUIRES cxx esp_driver_gpio esp_driver_i2c esp_driver_i2s esp_event esp_http_server esp_hw_support esp_netif esp_system esp_timer esp_wifi esp-tls freertos heap log mbedtls nvs_flash pthread esp_driver_uart esp_driver_spi esp_lcd esp_psram tcp_transport ${hap_sdk_selected_optional_requires}
)
set_target_properties(hap_esp32_sdk_binary PROPERTIES
  IMPORTED_LINK_INTERFACE_LANGUAGES CXX
)
include("${CMAKE_CURRENT_LIST_DIR}/cmake/HapEsp32DisplayBoardProfiles.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/cmake/HapDisplayAssets.cmake")
add_prebuilt_library(
  hap_qwen_mmi_core
  "${CMAKE_CURRENT_LIST_DIR}/lib/vendor/libqwen_sdk.a"
  PRIV_REQUIRES espressif__cjson
)
add_prebuilt_library(
  hap_qwen_mmi_payg
  "${CMAKE_CURRENT_LIST_DIR}/lib/vendor/libc_no_license.a"
)
add_prebuilt_library(
  hap_qwen_mmi_cmd
  "${CMAKE_CURRENT_LIST_DIR}/lib/vendor/libc_mmi_cmd.a"
  PRIV_REQUIRES espressif__cjson
)
add_prebuilt_library(
  hap_qwen_mmi_cmd_volume
  "${CMAKE_CURRENT_LIST_DIR}/lib/vendor/libc_mmi_cmd_volume.a"
  PRIV_REQUIRES espressif__cjson
)
target_compile_features(${COMPONENT_LIB} INTERFACE c_std_11 cxx_std_17)
target_link_libraries(${COMPONENT_LIB} INTERFACE "-u util_now_ms")
target_link_libraries(${COMPONENT_LIB} INTERFACE hap_esp32_sdk_binary hap_qwen_mmi_core hap_qwen_mmi_payg hap_qwen_mmi_cmd hap_qwen_mmi_cmd_volume)
