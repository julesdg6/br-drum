# BR-DRUM Zynthian Platform Integration
# 
# Builds the Zynthian-specific integration layer for BR-DRUM.
# This provides engine wrappers, controller mappings, and preset management
# optimized for Zynthian's JALV host environment on Raspberry Pi.

cmake_minimum_required(VERSION 3.10)

# Platform-specific settings
if(NOT CMAKE_SYSTEM_PROCESSOR MATCHES "arm|aarch64")
    message(WARNING "Zynthian platform is designed for ARM architecture (Raspberry Pi)")
endif()

# Zynthian integration library
add_library(br_drum_zynthian STATIC
    zynthian_engine.c
    controller_mappings.c
    preset_manager.c
)

target_include_directories(br_drum_zynthian
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_CURRENT_SOURCE_DIR}/../..
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/../lv2
)

# Link against core engine
target_link_libraries(br_drum_zynthian
    PUBLIC
        br_drum_core
)

# Zynthian-specific compiler flags
if(CMAKE_SYSTEM_PROCESSOR MATCHES "aarch64")
    # Raspberry Pi 5 (ARMv8-A 64-bit)
    target_compile_options(br_drum_zynthian PRIVATE
        -O3
        -mcpu=cortex-a72
        -mtune=cortex-a72
    )
elseif(CMAKE_SYSTEM_PROCESSOR MATCHES "arm")
    # Raspberry Pi 3/4 (ARMv7 or ARMv6)
    target_compile_options(br_drum_zynthian PRIVATE
        -O3
        -mcpu=cortex-a53
        -mtune=cortex-a53
        -mfpu=neon-fp-armv8
        -mfloat-abi=hard
    )
endif()

# Install rules
install(TARGETS br_drum_zynthian
    ARCHIVE DESTINATION lib
)

install(FILES
    zynthian_engine.h
    controller_mappings.h
    preset_manager.h
    DESTINATION include/br-drum/zynthian
)

# Installation scripts
install(PROGRAMS
    installation_scripts/install-br-drum.sh
    installation_scripts/uninstall-br-drum.sh
    DESTINATION bin
)

# Message for user
message(STATUS "Zynthian platform integration enabled")
message(STATUS "  - Engine wrapper: zynthian_engine")
message(STATUS "  - Controller mappings: controller_mappings")
message(STATUS "  - Preset manager: preset_manager")
