include_guard(GLOBAL)

# 构建 esp_emote_assets 0.1.2 原版资源并接入 ESP-IDF flash 目标。
# 在 Product 根 CMakeLists.txt 的 project() 之后调用一次。必须已选择 SDK 的
# esp32-esp-emote-renderer 并声明匹配的官方组件；本函数不下载组件、不创建分区。
# 内部复用 build_speaker_assets_bin()，不传 external_path，不改绘/重编码 EAF。
#
# 参数：
#   PARTITION 必填。产品分区表中已声明的资源分区名。
#   RESOLUTION 必填。320_240、360_360 或 1024_600；必须匹配 Renderer 和 Provider。
#   OUTPUT 必填。构建目录内的绝对 .bin 路径。
#
# 文件名容量取 CONFIG_MMAP_FILE_NAME_LENGTH，与运行时 mmap_assets 共用配置；
# 容量须包含 UTF-8 文件名和结尾 NUL，不足时配置失败并报告所需容量。
# 资源内容、JSON、官方打包脚本变化时重新构建；首次和增量构建均检查镜像是否
# 超出实际分区，失败阻止 flash。
# 资源保留在产品构建目录中，不进入 SDK 静态库或空 Scaffold。
function(hap_generate_esp_emote_default_assets)
  cmake_parse_arguments(HAP_EMOTE_DEFAULT "" "PARTITION;RESOLUTION;OUTPUT" "" ${ARGN})
  if(HAP_EMOTE_DEFAULT_UNPARSED_ARGUMENTS OR
     HAP_EMOTE_DEFAULT_KEYWORDS_MISSING_VALUES OR
     NOT HAP_EMOTE_DEFAULT_PARTITION OR
     NOT HAP_EMOTE_DEFAULT_RESOLUTION MATCHES "^(320_240|360_360|1024_600)$" OR
     NOT IS_ABSOLUTE "${HAP_EMOTE_DEFAULT_OUTPUT}")
    message(FATAL_ERROR
      "hap_generate_esp_emote_default_assets invalid_arguments requires PARTITION RESOLUTION OUTPUT")
  endif()
  file(RELATIVE_PATH output_relative "${CMAKE_BINARY_DIR}" "${HAP_EMOTE_DEFAULT_OUTPUT}")
  if(output_relative MATCHES "^\\.\\.(/|$)" OR NOT output_relative MATCHES "\\.bin$")
    message(FATAL_ERROR
      "hap_generate_esp_emote_default_assets invalid_output requires build directory .bin")
  endif()
  if(NOT COMMAND build_speaker_assets_bin OR NOT DEFINED CONFIG_MMAP_FILE_NAME_LENGTH)
    message(FATAL_ERROR
      "hap_generate_esp_emote_default_assets missing_dependency requires esp_emote_assets and esp_emote_expression after project()")
  endif()
  partition_table_get_partition_info(asset_partition_size
    "--partition-name ${HAP_EMOTE_DEFAULT_PARTITION}" "size")
  if(NOT asset_partition_size)
    message(FATAL_ERROR
      "hap_generate_esp_emote_default_assets missing_partition name=${HAP_EMOTE_DEFAULT_PARTITION}")
  endif()

  get_component_path("esp_emote_assets" asset_root)
  file(READ "${asset_root}/${HAP_EMOTE_DEFAULT_RESOLUTION}/config.json" asset_config)
  string(JSON asset_collection GET "${asset_config}" emoji_collection)
  string(JSON asset_font GET "${asset_config}" text_font)
  string(JSON asset_wakenet GET "${asset_config}" wakenet_model)
  # build.py 将字体、模型、选中的 EAF 和集合内所有图标按基名写入 mmap 表。
  set(asset_names index.json)
  if(NOT asset_font STREQUAL "none")
    list(APPEND asset_names "${asset_font}.bin")
  endif()
  if(NOT asset_wakenet STREQUAL "none")
    list(APPEND asset_names "${asset_wakenet}")
  endif()
  file(GLOB_RECURSE asset_collection_files CONFIGURE_DEPENDS
    "${asset_root}/${asset_collection}/*")
  foreach(asset_file IN LISTS asset_collection_files)
    get_filename_component(asset_name "${asset_file}" NAME)
    string(TOLOWER "${asset_name}" asset_name_lower)
    if(asset_name_lower MATCHES "\\.bin$" OR asset_name_lower STREQUAL "listen.eaf")
      list(APPEND asset_names "${asset_name}")
    endif()
  endforeach()
  set(emote_config_path "${asset_root}/${HAP_EMOTE_DEFAULT_RESOLUTION}/emote.json")
  if(EXISTS "${emote_config_path}")
    file(READ "${emote_config_path}" emote_config)
    string(JSON emote_count LENGTH "${emote_config}")
    if(emote_count GREATER 0)
      math(EXPR emote_last "${emote_count} - 1")
      foreach(emote_index RANGE ${emote_last})
        string(JSON emote_source GET "${emote_config}" ${emote_index} src)
        list(APPEND asset_names "${emote_source}")
      endforeach()
    endif()
  endif()
  foreach(asset_file IN LISTS asset_names)
    get_filename_component(asset_name "${asset_file}" NAME)
    string(LENGTH "${asset_name}" asset_name_bytes)
    if(asset_name_bytes GREATER_EQUAL CONFIG_MMAP_FILE_NAME_LENGTH)
      math(EXPR required_name_length "${asset_name_bytes} + 1")
      message(FATAL_ERROR
        "hap_generate_esp_emote_default_assets filename_overflow name=${asset_name} requires CONFIG_MMAP_FILE_NAME_LENGTH>=${required_name_length} (including NUL), configured=${CONFIG_MMAP_FILE_NAME_LENGTH}")
    endif()
  endforeach()
  build_speaker_assets_bin("${HAP_EMOTE_DEFAULT_PARTITION}"
    "${HAP_EMOTE_DEFAULT_RESOLUTION}" "${HAP_EMOTE_DEFAULT_OUTPUT}"
    "${CONFIG_MMAP_FILE_NAME_LENGTH}")
  # 官方命令只依赖 build_all.py；补全其读取的输入，使正常增量构建保持一致。
  file(GLOB_RECURSE asset_inputs CONFIGURE_DEPENDS
    "${asset_root}/${HAP_EMOTE_DEFAULT_RESOLUTION}/*.json"
    "${asset_root}/${asset_collection}/*"
    "${asset_root}/font/${asset_font}.bin"
    "${asset_root}/wakenet/${asset_wakenet}"
    "${asset_root}/scripts/spiffs_assets/*.py")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
    "${asset_root}/${HAP_EMOTE_DEFAULT_RESOLUTION}/config.json"
    "${emote_config_path}")

  # 上游 0.1.2 仅在配置期检查已存在的镜像；把检查接到生成命令之后覆盖首次构建。
  set(asset_check "${HAP_EMOTE_DEFAULT_OUTPUT}.check.cmake")
  file(CONFIGURE OUTPUT "${asset_check}" CONTENT [[
file(SIZE "@HAP_EMOTE_DEFAULT_OUTPUT@" asset_size)
if(asset_size GREATER @asset_partition_size@)
  message(FATAL_ERROR "hap_generate_esp_emote_default_assets partition_overflow bytes=${asset_size} capacity=@asset_partition_size@")
endif()
message(STATUS "hap_generate_esp_emote_default_assets validated bytes=${asset_size} capacity=@asset_partition_size@")
]] @ONLY)
  add_custom_command(OUTPUT "${HAP_EMOTE_DEFAULT_OUTPUT}" APPEND
    COMMAND "${CMAKE_COMMAND}" -P "${asset_check}"
    DEPENDS ${asset_inputs} "${asset_check}")
  esptool_py_flash_to_partition(flash "${HAP_EMOTE_DEFAULT_PARTITION}"
    "${HAP_EMOTE_DEFAULT_OUTPUT}")
endfunction()

# 把已有 RGB565 素材目录打包成静态 C Bundle，并把生成的 .c 加入 TARGET 编译。
#
# 参数：
#   TARGET    必填。已存在的 CMake Target；生成的 .c 加入其源码，生成目录
#             加入其私有 include 路径。
#   NAME      必填。C 标识符（^[A-Za-z_][A-Za-z0-9_]*$），用作生成的 C/H
#             文件名与素材符号名。
#   DIRECTORY 必填。素材目录，必须包含 manifest.json 和若干 .rgb565 帧；
#             帧格式约束见 hap_bootstrap/output/display/display.h。
#
# 构建期调用 hap_display_asset_tool.py bundle，在
# CMAKE_CURRENT_BINARY_DIR/hap-display-assets/<NAME>/ 下生成 <NAME>.c/.h；
# 工具或输入变化时自动重新生成。要求 CMake 能找到 Python3 解释器。
function(hap_generate_display_asset_bundle)
  cmake_parse_arguments(
    HAP_ASSET
    ""
    "TARGET;NAME;DIRECTORY"
    ""
    ${ARGN}
  )
  if(NOT HAP_ASSET_TARGET OR NOT TARGET "${HAP_ASSET_TARGET}")
    message(FATAL_ERROR "hap_generate_display_asset_bundle requires TARGET")
  endif()
  if(NOT HAP_ASSET_NAME MATCHES "^[A-Za-z_][A-Za-z0-9_]*$")
    message(FATAL_ERROR "display asset NAME must be a C identifier")
  endif()
  if(NOT IS_DIRECTORY "${HAP_ASSET_DIRECTORY}" OR
     NOT EXISTS "${HAP_ASSET_DIRECTORY}/manifest.json")
    message(FATAL_ERROR
      "display asset DIRECTORY must contain manifest.json")
  endif()

  find_package(Python3 REQUIRED COMPONENTS Interpreter)
  set(asset_output_dir
      "${CMAKE_CURRENT_BINARY_DIR}/hap-display-assets/${HAP_ASSET_NAME}")
  set(asset_source "${asset_output_dir}/${HAP_ASSET_NAME}.c")
  set(asset_header "${asset_output_dir}/${HAP_ASSET_NAME}.h")
  file(GLOB asset_inputs CONFIGURE_DEPENDS
       "${HAP_ASSET_DIRECTORY}/*.rgb565"
       "${HAP_ASSET_DIRECTORY}/manifest.json")
  add_custom_command(
    OUTPUT "${asset_source}" "${asset_header}"
    COMMAND
      "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/hap_display_asset_tool.py"
      bundle
      --input-dir "${HAP_ASSET_DIRECTORY}"
      --output-c "${asset_source}"
      --output-h "${asset_header}"
      --symbol "${HAP_ASSET_NAME}"
    DEPENDS
      "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/hap_display_asset_tool.py"
      ${asset_inputs}
    VERBATIM
  )
  target_sources("${HAP_ASSET_TARGET}" PRIVATE "${asset_source}")
  target_include_directories("${HAP_ASSET_TARGET}" PRIVATE "${asset_output_dir}")
endfunction()

# 把 ESP Emote 暂存目录中 EAF 的纯黑不透明调色板项改为透明，并生成一个构建戳。
#
# 仅在上游动画以纯黑作为画布、又需要透出 Product 背景时使用。处理会同时移除
# 动画中真正使用 RGB(0,0,0) 绘制的细节，因此优先选择原生带透明通道的 EAF，
# 不能把本函数当作所有表情的默认步骤。
#
# 参数：
#   DIRECTORY         必填。构建目录中的 EAF 暂存目录，绝不能指向源码素材目录；
#                     工具会就地修改暂存副本。
#   OUTPUT_STAMP      必填。成功处理后写入的构建戳路径，供 target/依赖图引用。
#   DEPENDS           必填。源 EAF 文件列表；任何输入变化都会重新生成构建戳。
#   PYTHON_EXECUTABLE 可选。指定能运行 SDK 工具的 Python；默认使用 CMake
#                     find_package(Python3) 找到的解释器。
#
# 本函数只注册 add_custom_command，不自动创建 target，也不生成 assets 分区镜像。
# 调用方应让自己的资源打包 target 依赖 OUTPUT_STAMP，再使用官方
# build_speaker_assets_bin() 生成 expression_assets.bin。
function(hap_make_esp_emote_eaf_key_transparent)
  cmake_parse_arguments(
    HAP_EMOTE_EAF_KEY
    ""
    "DIRECTORY;OUTPUT_STAMP;PYTHON_EXECUTABLE"
    "DEPENDS"
    ${ARGN}
  )
  if(NOT HAP_EMOTE_EAF_KEY_DIRECTORY)
    message(FATAL_ERROR
      "hap_make_esp_emote_eaf_key_transparent requires a staged DIRECTORY")
  endif()
  if(NOT HAP_EMOTE_EAF_KEY_OUTPUT_STAMP)
    message(FATAL_ERROR
      "hap_make_esp_emote_eaf_key_transparent requires OUTPUT_STAMP")
  endif()
  if(NOT HAP_EMOTE_EAF_KEY_DEPENDS)
    message(FATAL_ERROR
      "hap_make_esp_emote_eaf_key_transparent requires source EAF DEPENDS")
  endif()
  find_package(Python3 REQUIRED COMPONENTS Interpreter)
  if(HAP_EMOTE_EAF_KEY_PYTHON_EXECUTABLE)
    set(eaf_python "${HAP_EMOTE_EAF_KEY_PYTHON_EXECUTABLE}")
  else()
    set(eaf_python "${Python3_EXECUTABLE}")
  endif()
  add_custom_command(
    OUTPUT "${HAP_EMOTE_EAF_KEY_OUTPUT_STAMP}"
    COMMAND "${eaf_python}"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/hap_display_asset_tool.py"
            emote-eaf-key
            --directory "${HAP_EMOTE_EAF_KEY_DIRECTORY}"
            --output-stamp "${HAP_EMOTE_EAF_KEY_OUTPUT_STAMP}"
    DEPENDS
      "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/hap_display_asset_tool.py"
      ${HAP_EMOTE_EAF_KEY_DEPENDS}
    VERBATIM
  )
endfunction()

# 把 PNG/JPEG/GIF 转成 Raw Asset Renderer 可直接注册的 RGB565 C Bundle。
#
# 该函数同时完成“图片转换 + manifest 生成 + C/H Bundle 生成 + 加入 TARGET”，
# Product/Agent 不需要也不应手工运行 Python、提交 .rgb565 中间文件或粘贴像素数组。
# 转换发生在正常 CMake 构建图中；SOURCE 或参数变化会自动重新生成。
#
# 参数：
#   TARGET            必填。已存在的 Product Component CMake Target。
#   NAME              必填。生成 C/H 文件和符号使用的合法 C 标识符。
#   SOURCE            必填。普通 PNG、JPG、JPEG 或 GIF 文件，不能是目录/符号链接。
#   ASSET_NAME        必填。Product Scene 的 IMAGE asset_name 或 EXPRESSION 映射目标，
#                     最长 95 字节；不是文件路径。
#   WIDTH/HEIGHT      必填。目标 Slot 的精确物理像素尺寸，不一定等于整块 Panel；
#                     生成的每帧固定为 WIDTH * HEIGHT * 2 字节。
#   FIT               可选。stretch/contain/cover，默认 contain。
#   ANCHOR            可选。九宫格锚点，默认 center；只在 contain/cover 有裁剪或
#                     留白时影响摆放。
#   BACKGROUND        可选。contain 留白使用的 RRGGBB，默认 000000，不带 #。
#   RESAMPLE          可选。nearest/bilinear/bicubic/lanczos，默认 lanczos。
#   DURATION_MS       可选。覆盖所有帧时长。多帧或循环素材必须大于 0；0 只适用于
#                     单帧且不循环的静态素材。
#   LOOP              可选。AUTO/TRUE/FALSE，默认 AUTO，保留 GIF 自身循环语义。
#   PYTHON_EXECUTABLE 可选。指定已安装 Pillow 的主机 Python。ESP-IDF Python 没有
#                     Pillow 时必须显式指定；本函数不会联网安装依赖。
#
# 示例：
#   hap_generate_display_asset_bundle_from_image(
#     TARGET ${COMPONENT_LIB}
#     NAME watchface_dashboard
#     SOURCE "${CMAKE_CURRENT_LIST_DIR}/../assets/dashboard.png"
#     ASSET_NAME "watchface.dashboard"
#     WIDTH 480 HEIGHT 480
#     FIT cover ANCHOR center BACKGROUND 000000
#   )
#
# 生成 Header 位于构建目录，并导出 NAME 对应的 hap_display_asset_mapping_t；
# Composition 包含该生成 Header，把 Mapping 注册给 Raw Asset Renderer。不要把生成
# 目录、manifest、RGB565 或固件产物复制回源码目录。
function(hap_generate_display_asset_bundle_from_image)
  set(image_one_value_args
      TARGET NAME SOURCE ASSET_NAME WIDTH HEIGHT FIT ANCHOR BACKGROUND RESAMPLE
      DURATION_MS LOOP PYTHON_EXECUTABLE)
  cmake_parse_arguments(
    HAP_IMAGE
    ""
    "${image_one_value_args}"
    ""
    ${ARGN}
  )
  if(NOT HAP_IMAGE_TARGET OR NOT TARGET "${HAP_IMAGE_TARGET}")
    message(FATAL_ERROR
      "hap_generate_display_asset_bundle_from_image requires TARGET")
  endif()
  if(NOT HAP_IMAGE_NAME MATCHES "^[A-Za-z_][A-Za-z0-9_]*$")
    message(FATAL_ERROR "display asset NAME must be a C identifier")
  endif()
  if(NOT EXISTS "${HAP_IMAGE_SOURCE}" OR
     IS_DIRECTORY "${HAP_IMAGE_SOURCE}" OR
     IS_SYMLINK "${HAP_IMAGE_SOURCE}")
    message(FATAL_ERROR "display asset SOURCE must be a regular image file")
  endif()
  if(NOT HAP_IMAGE_ASSET_NAME OR
     HAP_IMAGE_ASSET_NAME MATCHES "[\r\n]")
    message(FATAL_ERROR "display asset ASSET_NAME must be non-empty and one line")
  endif()
  string(LENGTH "${HAP_IMAGE_ASSET_NAME}" asset_name_length)
  if(asset_name_length GREATER 95)
    message(FATAL_ERROR "display asset ASSET_NAME must not exceed 95 characters")
  endif()
  foreach(dimension IN ITEMS WIDTH HEIGHT)
    if(NOT HAP_IMAGE_${dimension} MATCHES "^[1-9][0-9]*$")
      message(FATAL_ERROR "display asset ${dimension} must be a positive integer")
    endif()
  endforeach()

  if(NOT HAP_IMAGE_FIT)
    set(HAP_IMAGE_FIT contain)
  endif()
  if(NOT HAP_IMAGE_FIT MATCHES "^(stretch|contain|cover)$")
    message(FATAL_ERROR "display asset FIT must be stretch, contain, or cover")
  endif()
  if(NOT HAP_IMAGE_ANCHOR)
    set(HAP_IMAGE_ANCHOR center)
  endif()
  if(NOT HAP_IMAGE_ANCHOR MATCHES
     "^(top-left|top|top-right|left|center|right|bottom-left|bottom|bottom-right)$")
    message(FATAL_ERROR "display asset ANCHOR is invalid")
  endif()
  if(NOT HAP_IMAGE_BACKGROUND)
    set(HAP_IMAGE_BACKGROUND 000000)
  endif()
  string(LENGTH "${HAP_IMAGE_BACKGROUND}" background_length)
  if(NOT background_length EQUAL 6 OR
     NOT HAP_IMAGE_BACKGROUND MATCHES "^[0-9A-Fa-f]+$")
    message(FATAL_ERROR "display asset BACKGROUND must be six hexadecimal digits")
  endif()
  if(NOT HAP_IMAGE_RESAMPLE)
    set(HAP_IMAGE_RESAMPLE lanczos)
  endif()
  if(NOT HAP_IMAGE_RESAMPLE MATCHES "^(nearest|bilinear|bicubic|lanczos)$")
    message(FATAL_ERROR
      "display asset RESAMPLE must be nearest, bilinear, bicubic, or lanczos")
  endif()
  if(DEFINED HAP_IMAGE_DURATION_MS AND
     NOT HAP_IMAGE_DURATION_MS MATCHES "^[0-9]+$")
    message(FATAL_ERROR
      "display asset DURATION_MS must be a non-negative integer")
  endif()
  if("${HAP_IMAGE_LOOP}" STREQUAL "")
    set(HAP_IMAGE_LOOP auto)
  endif()
  string(TOLOWER "${HAP_IMAGE_LOOP}" HAP_IMAGE_LOOP)
  if(NOT HAP_IMAGE_LOOP MATCHES "^(auto|true|false)$")
    message(FATAL_ERROR "display asset LOOP must be AUTO, TRUE, or FALSE")
  endif()

  find_package(Python3 REQUIRED COMPONENTS Interpreter)
  if(HAP_IMAGE_PYTHON_EXECUTABLE)
    set(asset_python "${HAP_IMAGE_PYTHON_EXECUTABLE}")
  else()
    set(asset_python "${Python3_EXECUTABLE}")
  endif()
  execute_process(
    COMMAND "${asset_python}" -c "import PIL"
    RESULT_VARIABLE pillow_status
    OUTPUT_QUIET
    ERROR_QUIET
  )
  if(NOT pillow_status EQUAL 0)
    message(FATAL_ERROR
      "hap_generate_display_asset_bundle_from_image requires a Python "
      "interpreter with Pillow; pass PYTHON_EXECUTABLE if the active "
      "ESP-IDF Python does not provide it")
  endif()

  set(asset_output_dir
      "${CMAKE_CURRENT_BINARY_DIR}/hap-display-assets/${HAP_IMAGE_NAME}")
  set(asset_intermediate_dir "${asset_output_dir}/rgb565")
  set(asset_source "${asset_output_dir}/${HAP_IMAGE_NAME}.c")
  set(asset_header "${asset_output_dir}/${HAP_IMAGE_NAME}.h")
  set(convert_arguments
      --input "${HAP_IMAGE_SOURCE}"
      --output-dir "${asset_intermediate_dir}"
      --asset-name "${HAP_IMAGE_ASSET_NAME}"
      --width "${HAP_IMAGE_WIDTH}"
      --height "${HAP_IMAGE_HEIGHT}"
      --fit "${HAP_IMAGE_FIT}"
      --anchor "${HAP_IMAGE_ANCHOR}"
      --background "${HAP_IMAGE_BACKGROUND}"
      --resample "${HAP_IMAGE_RESAMPLE}"
      --loop "${HAP_IMAGE_LOOP}")
  if(DEFINED HAP_IMAGE_DURATION_MS)
    list(APPEND convert_arguments --duration-ms "${HAP_IMAGE_DURATION_MS}")
  endif()
  add_custom_command(
    OUTPUT "${asset_source}" "${asset_header}"
    COMMAND
      "${asset_python}"
      "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/hap_display_asset_tool.py"
      convert-and-bundle
      ${convert_arguments}
      --output-c "${asset_source}"
      --output-h "${asset_header}"
      --symbol "${HAP_IMAGE_NAME}"
    DEPENDS
      "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/hap_display_asset_tool.py"
      "${HAP_IMAGE_SOURCE}"
    VERBATIM
  )
  target_sources("${HAP_IMAGE_TARGET}" PRIVATE "${asset_source}")
  target_include_directories(
    "${HAP_IMAGE_TARGET}" PRIVATE "${asset_output_dir}")
endfunction()

# 把 PNG/JPEG Product 图稿转换成 ESP Emote 静态 image 对象使用的 RGB565A8 .bin。
#
# 该输出不是独立可烧录分区，也不会自动进入 libhap.a。OUTPUT 应位于 Product 的
# ESP Emote 构建暂存目录（通常是 emoji_large/<icon_name>.bin），随后由官方
# build_speaker_assets_bin() 连同 layout.json、emote.json 和 EAF 一起生成
# expression_assets.bin。Composition 使用
# HAP_ESP32_EMOTE_STATIC_IMAGE_MAPPING_INITIALIZER(object_name, icon_name)
# 把 layout.json 对象与这里的 .bin 基名绑定。
#
# 参数：
#   SOURCE            必填。普通 PNG/JPEG 文件；透明 PNG 的 Alpha 会保留到 A8。
#   OUTPUT            必填。构建暂存目录中的 .bin 完整路径。
#   WIDTH/HEIGHT      必填。生成图标画布尺寸；全屏仪表盘通常等于 Panel 尺寸，
#                     小图标应使用自己的实际尺寸。
#   FIT               可选。stretch/contain/cover，默认 contain。
#   ANCHOR            可选。九宫格锚点，默认 center。
#   RESAMPLE          可选。nearest/bilinear/bicubic/lanczos，默认 lanczos。
#   SWAP_COLOR_BYTES  必填，只能为 0/1。必须引用产品板级模块的字节序
#                     配置，与运行时 framebuffer 共用同一来源。0 生成低字节在前
#                     的 RGB565；1 生成高字节在前的 RGB565。
#   PYTHON_EXECUTABLE 可选。已安装 Pillow 的主机 Python；本函数不会安装 Pillow。
#
# 输出 Header 使用 ESP32 小端字段，stride 固定为 WIDTH * 2；SWAP_COLOR_BYTES 只
# 影响随后 RGB565 Plane 中每个像素的两个字节，不影响 Header 或 A8 Plane。
#
# 示例：
#   hap_generate_esp_emote_icon(
#     SOURCE "${CMAKE_CURRENT_LIST_DIR}/../assets/dashboard.png"
#     OUTPUT "${ASSET_STAGE_DIR}/emoji_large/dashboard.bin"
#     WIDTH 480 HEIGHT 480 FIT cover ANCHOR center
#     SWAP_COLOR_BYTES
#       ${PRODUCT_DISPLAY_SWAP_COLOR_BYTES}
#   )
#
# 本函数只注册转换命令。调用方仍需创建依赖 OUTPUT 的 target，并将它接入官方资源
# 打包目标，才能在 flash 时写入 assets 分区。Product 运行时代码不调用 Python。
function(hap_generate_esp_emote_icon)
  cmake_parse_arguments(
    HAP_EMOTE_ICON
    ""
    "SOURCE;OUTPUT;WIDTH;HEIGHT;FIT;ANCHOR;RESAMPLE;SWAP_COLOR_BYTES;PYTHON_EXECUTABLE"
    ""
    ${ARGN}
  )
  if(NOT HAP_EMOTE_ICON_SOURCE OR
     NOT EXISTS "${HAP_EMOTE_ICON_SOURCE}" OR
     IS_DIRECTORY "${HAP_EMOTE_ICON_SOURCE}" OR
     IS_SYMLINK "${HAP_EMOTE_ICON_SOURCE}")
    message(FATAL_ERROR
      "hap_generate_esp_emote_icon requires a regular SOURCE image")
  endif()
  if(NOT HAP_EMOTE_ICON_OUTPUT)
    message(FATAL_ERROR "hap_generate_esp_emote_icon requires OUTPUT")
  endif()
  foreach(dimension IN ITEMS WIDTH HEIGHT)
    if(NOT HAP_EMOTE_ICON_${dimension} MATCHES "^[1-9][0-9]*$")
      message(FATAL_ERROR
        "ESP Emote image ${dimension} must be a positive integer")
    endif()
  endforeach()
  if(NOT HAP_EMOTE_ICON_FIT)
    set(HAP_EMOTE_ICON_FIT contain)
  endif()
  if(NOT HAP_EMOTE_ICON_FIT MATCHES "^(stretch|contain|cover)$")
    message(FATAL_ERROR
      "ESP Emote image FIT must be stretch, contain, or cover")
  endif()
  if(NOT HAP_EMOTE_ICON_ANCHOR)
    set(HAP_EMOTE_ICON_ANCHOR center)
  endif()
  if(NOT HAP_EMOTE_ICON_ANCHOR MATCHES
     "^(top-left|top|top-right|left|center|right|bottom-left|bottom|bottom-right)$")
    message(FATAL_ERROR "ESP Emote image ANCHOR is invalid")
  endif()
  if(NOT HAP_EMOTE_ICON_RESAMPLE)
    set(HAP_EMOTE_ICON_RESAMPLE lanczos)
  endif()
  if(NOT HAP_EMOTE_ICON_RESAMPLE MATCHES "^(nearest|bilinear|bicubic|lanczos)$")
    message(FATAL_ERROR
      "ESP Emote image RESAMPLE must be nearest, bilinear, bicubic, or lanczos")
  endif()
  if(NOT DEFINED HAP_EMOTE_ICON_SWAP_COLOR_BYTES OR
     NOT "${HAP_EMOTE_ICON_SWAP_COLOR_BYTES}" MATCHES "^[01]$")
    message(FATAL_ERROR
      "ESP Emote image SWAP_COLOR_BYTES must be 0 or 1 from the selected board configuration")
  endif()

  find_package(Python3 REQUIRED COMPONENTS Interpreter)
  if(HAP_EMOTE_ICON_PYTHON_EXECUTABLE)
    set(icon_python "${HAP_EMOTE_ICON_PYTHON_EXECUTABLE}")
  else()
    set(icon_python "${Python3_EXECUTABLE}")
  endif()
  execute_process(
    COMMAND "${icon_python}" -c "import PIL"
    RESULT_VARIABLE pillow_status
    OUTPUT_QUIET
    ERROR_QUIET
  )
  if(NOT pillow_status EQUAL 0)
    message(FATAL_ERROR
      "hap_generate_esp_emote_icon requires a Python interpreter with Pillow")
  endif()
  add_custom_command(
    OUTPUT "${HAP_EMOTE_ICON_OUTPUT}"
    COMMAND "${icon_python}"
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/hap_display_asset_tool.py"
            emote-icon
            --input "${HAP_EMOTE_ICON_SOURCE}"
            --output "${HAP_EMOTE_ICON_OUTPUT}"
            --width "${HAP_EMOTE_ICON_WIDTH}"
            --height "${HAP_EMOTE_ICON_HEIGHT}"
            --fit "${HAP_EMOTE_ICON_FIT}"
            --anchor "${HAP_EMOTE_ICON_ANCHOR}"
            --resample "${HAP_EMOTE_ICON_RESAMPLE}"
            --swap-color-bytes "${HAP_EMOTE_ICON_SWAP_COLOR_BYTES}"
    DEPENDS
      "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/hap_display_asset_tool.py"
      "${HAP_EMOTE_ICON_SOURCE}"
    VERBATIM
  )
endfunction()
