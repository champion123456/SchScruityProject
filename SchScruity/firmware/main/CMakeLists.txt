# 源文件按职责显式列出：入口、根生命周期、对象组装和产品行为各自独立。
# 新增 Button、Transport、LED 等能力时，继续按能力域增加子目录和源文件，
# 不要把所有实现重新堆进 composition.c。
idf_component_register(
  SRCS
    "../src/app_main.c"
    "../src/bootstrap.c"
    "../src/composition/composition.c"
    "../src/composition/credentials.c"
    "${FIRMWARE_CREDENTIAL_SOURCE}"
    "../src/product/product.c"
  INCLUDE_DIRS
    "../src/composition"
  PRIV_REQUIRES hap_esp32_sdk log
)

if(FIRMWARE_CREDENTIAL_SOURCE)
  target_compile_definitions(${COMPONENT_LIB} PRIVATE
    HAP_FIRMWARE_HAS_INJECTED_CREDENTIALS=1)
endif()

# Product 代码使用 C11，并把常见警告当作错误，尽早暴露脚手架扩展中的问题。
target_compile_features(${COMPONENT_LIB} PUBLIC c_std_11)
if(CMAKE_C_COMPILER_ID MATCHES "Clang|GNU")
  target_compile_options(${COMPONENT_LIB} PRIVATE -Wall -Wextra -Werror)
endif()

if(HAP_ENABLE_MEMORY_DIAGNOSTICS)
  target_compile_definitions(${COMPONENT_LIB} PRIVATE HAP_ENABLE_MEMORY_DIAGNOSTICS=1)
endif()
