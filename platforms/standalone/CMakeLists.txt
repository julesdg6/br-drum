# BR-DRUM Standalone Utility
# Command-line drum machine for testing the core engine

cmake_minimum_required(VERSION 3.16)
project(br-standalone
    VERSION 0.1.0
    LANGUAGES C
)

# C11 standard
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

# Strict warnings
add_compile_options(-Wall -Wextra -Wpedantic)

# Find required libraries
find_package(PkgConfig REQUIRED)

# Check for ALSA (optional - for live mode)
pkg_check_modules(ALSA alsa)
if(ALSA_FOUND)
    message(STATUS "ALSA found - enabling live audio output")
    add_definitions(-DHAVE_ALSA)
    include_directories(${ALSA_INCLUDE_DIRS})
    link_directories(${ALSA_LIBRARY_DIRS})
else()
    message(STATUS "ALSA not found - live mode disabled")
endif()

# Check for JACK (optional - for live mode)
pkg_check_modules(JACK jack)
if(JACK_FOUND)
    message(STATUS "JACK found - enabling JACK audio output")
    add_definitions(-DHAVE_JACK)
    include_directories(${JACK_INCLUDE_DIRS})
    link_directories(${JACK_LIBRARY_DIRS})
else()
    message(STATUS "JACK not found - JACK support disabled")
endif()

# Include core library headers
include_directories(${CMAKE_SOURCE_DIR}/../core)
include_directories(${CMAKE_SOURCE_DIR}/../core/engines)
include_directories(${CMAKE_SOURCE_DIR}/../core/dsp)

# Build standalone executable
add_executable(br-standalone
    main.c
)

# Link against core library
target_link_libraries(br-standalone
    br-drum-core
    m  # Math library for DSP operations
)

# Link ALSA if available
if(ALSA_FOUND)
    target_link_libraries(br-standalone ${ALSA_LIBRARIES})
endif()

# Link JACK if available
if(JACK_FOUND)
    target_link_libraries(br-standalone ${JACK_LIBRARIES})
endif()

# Set output directory
set_target_properties(br-standalone PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)

# Installation rules
install(TARGETS br-standalone
    RUNTIME DESTINATION bin
)

# Copy assets to build directory (for testing)
# Use CMAKE_SOURCE_DIR (root) + relative path to assets
file(COPY ${CMAKE_SOURCE_DIR}/assets/kits/
     DESTINATION ${CMAKE_BINARY_DIR}/assets/kits/)
file(COPY ${CMAKE_SOURCE_DIR}/assets/patterns/
     DESTINATION ${CMAKE_BINARY_DIR}/assets/patterns/)

message(STATUS "BR-DRUM Standalone Utility configured")
message(STATUS "  Core library: ${CMAKE_SOURCE_DIR}/../core")
message(STATUS "  Output binary: ${CMAKE_BINARY_DIR}/bin/br-standalone")
