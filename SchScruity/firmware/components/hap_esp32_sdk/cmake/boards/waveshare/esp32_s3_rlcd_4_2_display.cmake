# Waveshare ESP32-S3-RLCD-4.2 build-time Display contract.
#
# The same byte-order value is compiled into the Runtime Board Preset and is
# also available to the packaged host-side asset generator. It is not a Product
# override: changing it in only one phase would make generated RGB565 content
# disagree with the Provider's runtime input contract.
set(
  HAP_ESP32_BOARD_WAVESHARE_ESP32_S3_RLCD_4_2_DISPLAY_SWAP_COLOR_BYTES
  0
  CACHE INTERNAL
  "Waveshare RLCD-4.2 RGB565 adapter input byte swap"
  FORCE
)
