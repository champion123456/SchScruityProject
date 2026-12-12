# ESP-IDF loads this hook before evaluating component CMakeLists.txt files.
idf_build_get_property(hap_components BUILD_COMPONENTS)
foreach(hap_gsp IN ITEMS espressif__esp-gsp esp-gsp)
  if(hap_gsp IN_LIST hap_components)
    idf_component_get_property(hap_gsp_dir ${hap_gsp} COMPONENT_DIR)
    include("${hap_gsp_dir}/cmake/gsp_toolchain.cmake")
    include("${hap_gsp_dir}/cmake/gsp_compatibility.cmake")
    esp_gsp_resolve_gspc("${hap_gsp_dir}" hap_compiler hap_deps hap_source)
    esp_gsp_check_gspc_command(hap_version ${hap_compiler})
    # Preserve the native compiler's source dependencies for a GSP developer checkout.
    if(hap_compiler STREQUAL "${hap_gsp_dir}/ci/gspc-dev")
      file(GLOB_RECURSE hap_sources CONFIGURE_DEPENDS "${hap_gsp_dir}/tools/gspc/*.rs"
        "${hap_gsp_dir}/tools/gspc/Cargo.toml" "${hap_gsp_dir}/tools/gspc/Cargo.lock"
        "${hap_gsp_dir}/tools/gspc/*/Cargo.toml" "${hap_gsp_dir}/tools/gspc/*/build.rs")
      list(APPEND hap_deps ${hap_sources} "${hap_gsp_dir}/formats/gsp_format.yaml")
    endif()
    set(hap_checker "${CMAKE_CURRENT_LIST_DIR}/../tools/check_gsp_glyphs.py")
    set_property(GLOBAL PROPERTY ESP_GSPC_COMMAND "${PYTHON};${hap_checker};${hap_compiler};--")
    set_property(GLOBAL PROPERTY ESP_GSPC_DEPENDENCIES "${hap_deps};${hap_checker};${CMAKE_CURRENT_LIST_DIR}/../tools/check_scene_assets.py")
    break()
  endif()
endforeach()
