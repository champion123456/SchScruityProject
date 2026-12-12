include_guard(GLOBAL)

# Display Board Build Profiles are the build-time half of the matching
# Runtime Board Presets compiled into libhap.a. Keep physical constants that
# affect host-generated assets here so Product CMake and the Runtime Preset
# consume one value instead of maintaining independent 0/1 conventions.
include(
  "${CMAKE_CURRENT_LIST_DIR}/boards/waveshare/esp32_s3_rlcd_4_2_display.cmake"
)

foreach(profile_value IN ITEMS
    HAP_ESP32_BOARD_WAVESHARE_ESP32_S3_RLCD_4_2_DISPLAY_SWAP_COLOR_BYTES)
  if(NOT DEFINED ${profile_value} OR
     NOT "${${profile_value}}" MATCHES "^[01]$")
    message(FATAL_ERROR "${profile_value} must be 0 or 1")
  endif()
endforeach()
