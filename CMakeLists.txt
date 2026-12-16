cmake_minimum_required(VERSION 3.21)
project(PluginRuntimeRuntimeLogs VERSION 2.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(MSVC AND PLUGIN_RUNTIME_MSVC_SHOWINCLUDES_PREFIX)
    set(CMAKE_CL_SHOWINCLUDES_PREFIX "${PLUGIN_RUNTIME_MSVC_SHOWINCLUDES_PREFIX}")
endif()

find_package(WorkbenchHost 2.0.0 EXACT CONFIG REQUIRED)
if(NOT WorkbenchHost_BUNDLE_CONTRACT STREQUAL "8" OR NOT PluginRuntime_VERSION STREQUAL "0.5.0")
    message(FATAL_ERROR "This plugin requires Workbench contract 8 and PluginRuntime SDK 0.5.0")
endif()
include("${WorkbenchHost_CMAKE_DIR}/BundledService.cmake")
set(PLUGIN_RUNTIME_SDK_VERSION "${PluginRuntime_VERSION}")
function(plugin_runtime_target_defaults target)
    target_compile_features(${target} PUBLIC cxx_std_17)
    target_compile_options(${target} PRIVATE /W4 /permissive- /utf-8)
endfunction()

set(log_messages "${CMAKE_BINARY_DIR}/bin/system/runtime-logs/messages.en.json")
configure_file(i18n/messages.en.json "${log_messages}" COPYONLY)

add_library(plugin_runtime_desktop_logging STATIC runtime_log_archive.cpp runtime_log_query.cpp runtime_log_retention.cpp)
target_include_directories(plugin_runtime_desktop_logging PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}"
    "${WorkbenchHost_PRIVATE_INCLUDE_DIR}")
target_link_libraries(plugin_runtime_desktop_logging PUBLIC PluginRuntime::Core Qt5::Core)
plugin_runtime_target_defaults(plugin_runtime_desktop_logging)

add_executable(plugin_runtime_log_query log_query.cpp)
set_target_properties(plugin_runtime_log_query PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
target_link_libraries(plugin_runtime_log_query PRIVATE plugin_runtime_desktop_logging)
plugin_runtime_target_defaults(plugin_runtime_log_query)

plugin_runtime_add_bundled_service(plugin_runtime_desktop_logs org.pluginruntime.desktop.logs platform.desktop.logs activateDesktopLogs runtime-logs
    ICON "${CMAKE_CURRENT_SOURCE_DIR}/icon.png" MESSAGES "${log_messages}"
    README "${CMAKE_CURRENT_SOURCE_DIR}/extension-readme.md" CHANGELOG "${CMAKE_CURRENT_SOURCE_DIR}/CHANGELOG.md"
    LICENSE "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE")
target_sources(plugin_runtime_desktop_logs PRIVATE desktop_logs.cpp)
target_link_libraries(plugin_runtime_desktop_logs PRIVATE plugin_runtime_desktop_logging)

add_dependencies(plugin_runtime_desktop_logs_package plugin_runtime_log_query)
install(TARGETS plugin_runtime_log_query RUNTIME DESTINATION .)

include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
