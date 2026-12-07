# BR-DRUM LV2 Plugin
# CMake build - integrates with parent build system

cmake_minimum_required(VERSION 3.10)
project(br-drum-lv2 VERSION 0.1.0 LANGUAGES C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

# Find LV2
find_package(PkgConfig REQUIRED)
pkg_check_modules(LV2 REQUIRED lv2)

# Link against core static library
add_library(br-drum-core-static STATIC IMPORTED)
set_target_properties(br-drum-core-static PROPERTIES
    IMPORTED_LOCATION "${CMAKE_SOURCE_DIR}/build/core/libbr-drum-core.a"
    INTERFACE_INCLUDE_DIRECTORIES "${CMAKE_SOURCE_DIR}/core"
)

# Plugin source
add_library(br-drum-lv2 MODULE plugin.c)

target_include_directories(br-drum-lv2 PRIVATE
    ${LV2_INCLUDE_DIRS}
    ${CMAKE_SOURCE_DIR}/core
)

target_link_libraries(br-drum-lv2 PRIVATE
    ${LV2_LIBRARIES}
    br-drum-core-static
    m
)

target_compile_options(br-drum-lv2 PRIVATE
    ${LV2_CFLAGS_OTHER}
    -Wall -Wextra
)

# Bundle output structure
set(PLUGIN_BUNDLE_DIR "${CMAKE_BINARY_DIR}/br-drum.lv2")

add_custom_command(TARGET br-drum-lv2 POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory ${PLUGIN_BUNDLE_DIR}
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        $<TARGET_FILE:br-drum-lv2>
        ${PLUGIN_BUNDLE_DIR}/br-drum.so
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_CURRENT_SOURCE_DIR}/manifest.ttl
        ${PLUGIN_BUNDLE_DIR}/manifest.ttl
    COMMENT "Creating LV2 bundle structure"
)

# Install target
install(TARGETS br-drum-lv2
    LIBRARY DESTINATION ${PLUGIN_BUNDLE_DIR}
)

install(FILES manifest.ttl
    DESTINATION ${PLUGIN_BUNDLE_DIR}
)