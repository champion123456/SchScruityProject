include_guard(GLOBAL)

# 在 ESP-IDF project() 前加载产品配置和构建期凭证。
function(firmware_build_prepare)
  set(project_root "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/..")
  if(NOT SDKCONFIG)
    set(SDKCONFIG "${CMAKE_BINARY_DIR}/sdkconfig" PARENT_SCOPE)
  endif()

  if(SDKCONFIG_DEFAULTS)
    set(defaults_files ${SDKCONFIG_DEFAULTS})
  elseif(DEFINED ENV{SDKCONFIG_DEFAULTS} AND
         NOT "$ENV{SDKCONFIG_DEFAULTS}" STREQUAL "")
    set(defaults_files $ENV{SDKCONFIG_DEFAULTS})
  else()
    set(defaults_files "${project_root}/sdkconfig.defaults")
  endif()
  if(EXISTS "${project_root}/sdkconfig.defaults.local")
    list(APPEND defaults_files "${project_root}/sdkconfig.defaults.local")
  endif()
  list(REMOVE_DUPLICATES defaults_files)
  set(SDKCONFIG_DEFAULTS "${defaults_files}" PARENT_SCOPE)

  set(FIRMWARE_CREDENTIAL_SOURCE "")
  if(EXISTS "${project_root}/components/hap_esp32_sdk/include/hap_esp32_bootstrap/provider/bailian_qwen_mmi.h")
    _firmware_bailian_credentials_prepare()
  endif()
  set(FIRMWARE_CREDENTIAL_SOURCE "${FIRMWARE_CREDENTIAL_SOURCE}" PARENT_SCOPE)
endfunction()

set(_FIRMWARE_BAILIAN_PROVIDER "bailian_qwen_mmi")
set(_FIRMWARE_BAILIAN_MAX_CREDENTIAL_BYTES 512)
set(_FIRMWARE_BAILIAN_LOCAL_BUNDLE_SCHEMA_VERSION 1)

if(NOT DEFINED HAP_AGENT_PROVIDER)
  if(DEFINED ENV{HAP_AGENT_PROVIDER} AND NOT "$ENV{HAP_AGENT_PROVIDER}" STREQUAL "")
    set(HAP_AGENT_PROVIDER "$ENV{HAP_AGENT_PROVIDER}" CACHE STRING
        "Selected Agent Provider")
  else()
    set(HAP_AGENT_PROVIDER "none" CACHE STRING "Selected Agent Provider")
  endif()
endif()
set_property(CACHE HAP_AGENT_PROVIDER PROPERTY STRINGS
  none bailian_qwen_mmi simple_websocket custom)

if(NOT DEFINED HAP_BUILD_CONTEXT)
  if(DEFINED ENV{HAP_BUILD_CONTEXT} AND NOT "$ENV{HAP_BUILD_CONTEXT}" STREQUAL "")
    set(HAP_BUILD_CONTEXT "$ENV{HAP_BUILD_CONTEXT}" CACHE STRING
        "Firmware build context")
  else()
    set(HAP_BUILD_CONTEXT "local" CACHE STRING "Firmware build context")
  endif()
endif()
set_property(CACHE HAP_BUILD_CONTEXT PROPERTY STRINGS online local simulation)

if(NOT DEFINED HAP_BAILIAN_CREDENTIALS_MANIFEST)
  if(DEFINED ENV{HAP_BAILIAN_CREDENTIALS_MANIFEST})
    set(HAP_BAILIAN_CREDENTIALS_MANIFEST
        "$ENV{HAP_BAILIAN_CREDENTIALS_MANIFEST}" CACHE FILEPATH
        "Task-local Bailian credential manifest")
  else()
    set(HAP_BAILIAN_CREDENTIALS_MANIFEST "" CACHE FILEPATH
        "Task-local Bailian credential manifest")
  endif()
endif()

if(NOT DEFINED HAP_BAILIAN_LOCAL_CREDENTIALS_FILE)
  set(HAP_BAILIAN_LOCAL_CREDENTIALS_FILE
      "${CMAKE_CURRENT_LIST_DIR}/../.hap/bailian-credentials.json" CACHE FILEPATH
      "Downloaded source credential bundle for local rebuilds")
endif()

function(_firmware_bailian_json_string json_content field_name out_value)
  string(JSON field_type ERROR_VARIABLE type_error
         TYPE "${json_content}" "${field_name}")
  if(NOT type_error STREQUAL "NOTFOUND" OR NOT field_type STREQUAL "STRING")
    message(FATAL_ERROR
      "BAILIAN_CREDENTIALS_INVALID: local bundle field ${field_name} must be a string")
  endif()
  string(JSON field_value ERROR_VARIABLE value_error
         GET "${json_content}" "${field_name}")
  if(NOT value_error STREQUAL "NOTFOUND")
    message(FATAL_ERROR
      "BAILIAN_CREDENTIALS_INVALID: local bundle field ${field_name} is unavailable")
  endif()
  set(${out_value} "${field_value}" PARENT_SCOPE)
endfunction()

function(_firmware_bailian_load_local_bundle bundle_path)
  if(NOT IS_ABSOLUTE "${bundle_path}" OR NOT EXISTS "${bundle_path}" OR
     IS_DIRECTORY "${bundle_path}")
    message(FATAL_ERROR
      "BAILIAN_CREDENTIALS_INVALID: local credential bundle is unavailable")
  endif()
  file(READ "${bundle_path}" bundle_json)
  string(JSON schema_type ERROR_VARIABLE schema_type_error
         TYPE "${bundle_json}" schemaVersion)
  string(JSON schema_version ERROR_VARIABLE schema_value_error
         GET "${bundle_json}" schemaVersion)
  if(NOT schema_type_error STREQUAL "NOTFOUND" OR
     NOT schema_value_error STREQUAL "NOTFOUND" OR
     NOT schema_type STREQUAL "NUMBER" OR
     NOT schema_version EQUAL _FIRMWARE_BAILIAN_LOCAL_BUNDLE_SCHEMA_VERSION)
    message(FATAL_ERROR
      "BAILIAN_CREDENTIALS_INVALID: unsupported local bundle schema")
  endif()

  _firmware_bailian_json_string("${bundle_json}" provider bundle_provider)
  _firmware_bailian_json_string("${bundle_json}" apiKey bundle_api_key)
  _firmware_bailian_json_string("${bundle_json}" workspaceId bundle_workspace_id)
  _firmware_bailian_json_string("${bundle_json}" appId bundle_app_id)
  _firmware_bailian_json_string("${bundle_json}" revision bundle_revision)
  if(NOT bundle_provider STREQUAL "${_FIRMWARE_BAILIAN_PROVIDER}" OR
     "${bundle_revision}" STREQUAL "")
    message(FATAL_ERROR
      "BAILIAN_CREDENTIALS_INVALID: local bundle identity is invalid")
  endif()

  set(local_private_dir "${CMAKE_BINARY_DIR}/hap-private-local")
  file(MAKE_DIRECTORY "${local_private_dir}")
  set(local_api_key_file "${local_private_dir}/api_key.bin")
  set(local_workspace_id_file "${local_private_dir}/workspace_id.bin")
  set(local_app_id_file "${local_private_dir}/app_id.bin")
  file(WRITE "${local_api_key_file}" "${bundle_api_key}")
  file(WRITE "${local_workspace_id_file}" "${bundle_workspace_id}")
  file(WRITE "${local_app_id_file}" "${bundle_app_id}")

  set(HAP_BAILIAN_SNAPSHOT_STATUS "READY" PARENT_SCOPE)
  set(HAP_BAILIAN_SNAPSHOT_REVISION "${bundle_revision}" PARENT_SCOPE)
  set(HAP_BAILIAN_EXPECTED_REVISION "${bundle_revision}" PARENT_SCOPE)
  set(HAP_BAILIAN_API_KEY_FILE "${local_api_key_file}" PARENT_SCOPE)
  set(HAP_BAILIAN_WORKSPACE_ID_FILE "${local_workspace_id_file}" PARENT_SCOPE)
  set(HAP_BAILIAN_PLATFORM_APP_ID_FILE "${local_app_id_file}" PARENT_SCOPE)
endfunction()

function(_firmware_bailian_read_bytes file_path field_name required max_size
         out_c_bytes out_size)
  if("${file_path}" STREQUAL "")
    if(required)
      message(FATAL_ERROR "BAILIAN_CREDENTIALS_MISSING: ${field_name} path is empty")
    endif()
    set(${out_c_bytes} "" PARENT_SCOPE)
    set(${out_size} 0 PARENT_SCOPE)
    return()
  endif()
  if(NOT IS_ABSOLUTE "${file_path}" OR NOT EXISTS "${file_path}")
    message(FATAL_ERROR
      "BAILIAN_CREDENTIALS_MISSING: ${field_name} file is unavailable")
  endif()
  file(SIZE "${file_path}" byte_size)
  if((required AND byte_size EQUAL 0) OR byte_size GREATER max_size)
    message(FATAL_ERROR
      "BAILIAN_CREDENTIALS_INVALID: ${field_name} size is outside 1..${max_size}")
  endif()
  if(byte_size EQUAL 0)
    set(${out_c_bytes} "" PARENT_SCOPE)
    set(${out_size} 0 PARENT_SCOPE)
    return()
  endif()
  file(READ "${file_path}" raw_hex HEX)
  string(REGEX REPLACE "([0-9a-fA-F][0-9a-fA-F])" "0x\\1, "
         c_bytes "${raw_hex}")
  string(FIND "${c_bytes}" "0x00," nul_position)
  if(NOT nul_position EQUAL -1)
    message(FATAL_ERROR
      "BAILIAN_CREDENTIALS_INVALID: ${field_name} contains an embedded NUL")
  endif()
  set(${out_c_bytes} "${c_bytes}" PARENT_SCOPE)
  set(${out_size} "${byte_size}" PARENT_SCOPE)
endfunction()

function(_firmware_bailian_credentials_prepare)
  if("${HAP_AGENT_PROVIDER}" STREQUAL "")
    message(FATAL_ERROR "HAP_AGENT_PROVIDER must not be empty")
  endif()
  if(NOT HAP_BUILD_CONTEXT STREQUAL "online" AND
     NOT HAP_BUILD_CONTEXT STREQUAL "local" AND
     NOT HAP_BUILD_CONTEXT STREQUAL "simulation")
    message(FATAL_ERROR "Unsupported HAP_BUILD_CONTEXT=${HAP_BUILD_CONTEXT}")
  endif()

  set(require_credentials OFF)
  if(HAP_BUILD_CONTEXT STREQUAL "online" AND
     HAP_AGENT_PROVIDER STREQUAL "${_FIRMWARE_BAILIAN_PROVIDER}")
    set(require_credentials ON)
  endif()
  set(HAP_REQUIRE_BAILIAN_CREDENTIALS "${require_credentials}" CACHE INTERNAL
      "Whether this build strictly requires Bailian credentials" FORCE)

  set(HAP_BAILIAN_SNAPSHOT_STATUS "MISSING")
  set(HAP_BAILIAN_SNAPSHOT_REVISION "")
  set(HAP_BAILIAN_EXPECTED_REVISION "")
  set(HAP_BAILIAN_API_KEY_FILE "")
  set(HAP_BAILIAN_WORKSPACE_ID_FILE "")
  set(HAP_BAILIAN_PLATFORM_APP_ID_FILE "")
  set(manifest_selected OFF)
  if(NOT "${HAP_BAILIAN_CREDENTIALS_MANIFEST}" STREQUAL "")
    set(manifest_selected ON)
    if(NOT IS_ABSOLUTE "${HAP_BAILIAN_CREDENTIALS_MANIFEST}" OR
       NOT EXISTS "${HAP_BAILIAN_CREDENTIALS_MANIFEST}")
      if(require_credentials)
        message(FATAL_ERROR
          "BAILIAN_CREDENTIALS_MISSING: task manifest is unavailable")
      endif()
    else()
      include("${HAP_BAILIAN_CREDENTIALS_MANIFEST}")
    endif()
  endif()
  if(HAP_BUILD_CONTEXT STREQUAL "local" AND
     HAP_AGENT_PROVIDER STREQUAL "${_FIRMWARE_BAILIAN_PROVIDER}" AND
     NOT manifest_selected AND
     EXISTS "${HAP_BAILIAN_LOCAL_CREDENTIALS_FILE}")
    _firmware_bailian_load_local_bundle("${HAP_BAILIAN_LOCAL_CREDENTIALS_FILE}")
  endif()

  set(use_real_credentials OFF)
  if(HAP_AGENT_PROVIDER STREQUAL "${_FIRMWARE_BAILIAN_PROVIDER}" AND
     HAP_BAILIAN_SNAPSHOT_STATUS STREQUAL "READY")
    if("${HAP_BAILIAN_SNAPSHOT_REVISION}" STREQUAL "" OR
       "${HAP_BAILIAN_EXPECTED_REVISION}" STREQUAL "" OR
       NOT HAP_BAILIAN_SNAPSHOT_REVISION STREQUAL HAP_BAILIAN_EXPECTED_REVISION)
      if(require_credentials)
        message(FATAL_ERROR
          "BAILIAN_CREDENTIALS_STALE: task revision does not match")
      endif()
    else()
      set(use_real_credentials ON)
    endif()
  elseif(require_credentials)
    if(HAP_BAILIAN_SNAPSHOT_STATUS STREQUAL "STALE" OR
       HAP_BAILIAN_SNAPSHOT_STATUS STREQUAL "REVISION_MISMATCH")
      message(FATAL_ERROR "BAILIAN_CREDENTIALS_STALE: daemon snapshot is stale")
    endif()
    message(FATAL_ERROR "BAILIAN_CREDENTIALS_MISSING: daemon snapshot is not ready")
  endif()

  if(use_real_credentials)
    _firmware_bailian_read_bytes("${HAP_BAILIAN_API_KEY_FILE}" "API Key" TRUE
      ${_FIRMWARE_BAILIAN_MAX_CREDENTIAL_BYTES} api_key_bytes api_key_size)
    _firmware_bailian_read_bytes("${HAP_BAILIAN_WORKSPACE_ID_FILE}" "Workspace ID" TRUE
      ${_FIRMWARE_BAILIAN_MAX_CREDENTIAL_BYTES} workspace_id_bytes workspace_id_size)
    _firmware_bailian_read_bytes("${HAP_BAILIAN_PLATFORM_APP_ID_FILE}" "App ID" FALSE
      ${_FIRMWARE_BAILIAN_MAX_CREDENTIAL_BYTES} app_id_bytes app_id_size)

    set(generated_dir "${CMAKE_BINARY_DIR}/hap-private-generated")
    file(MAKE_DIRECTORY "${generated_dir}")
    set(generated_source "${generated_dir}/bailian_credentials.c")
    file(WRITE "${generated_source}"
"#include <stdbool.h>\n#include <stdint.h>\n\n#include \"credentials.h\"\n#include <hap_esp32_bootstrap/provider/bailian_qwen_mmi.h>\n\nstatic const uint8_t s_api_key[] = { ${api_key_bytes} };\nstatic const uint8_t s_workspace_id[] = { ${workspace_id_bytes} };\nstatic const uint8_t s_platform_app_id[] = { ${app_id_bytes}0x00 };\n\nbool hap_firmware_bailian_credentials_available(void)\n{\n    return true;\n}\n\nhap_status_t hap_firmware_bailian_credentials_apply(hap_credential_store_t *store)\n{\n    return hap_esp32_bootstrap_bailian_qwen_mmi_provision_development(\n        store, s_api_key, (uint32_t)sizeof(s_api_key),\n        s_workspace_id, (uint32_t)sizeof(s_workspace_id));\n}\n\nconst char *hap_firmware_bailian_platform_app_id(void)\n{\n    return (const char *)s_platform_app_id;\n}\n")
    set(credential_source "${generated_source}")
    set(HAP_BAILIAN_CREDENTIALS_EMBEDDED ON CACHE INTERNAL
        "Whether real Bailian credentials are embedded" FORCE)
  else()
    set(credential_source "")
    set(HAP_BAILIAN_CREDENTIALS_EMBEDDED OFF CACHE INTERNAL
        "Whether real Bailian credentials are embedded" FORCE)
  endif()
  set(FIRMWARE_CREDENTIAL_SOURCE "${credential_source}" PARENT_SCOPE)
endfunction()
