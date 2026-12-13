cmake_minimum_required(VERSION 3.16)
project(BR-Drum
    VERSION 0.1.0
    LANGUAGES C
)

# C11 standard
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

# Build type default
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# Strict warnings
add_compile_options(-Wall -Wextra -Wpedantic)

# Core library
add_subdirectory(core)

# Tests
enable_testing()
add_subdirectory(tests)

# Standalone utility (optional - for testing and benchmarking)
option(BUILD_STANDALONE "Build standalone command-line utility" ON)
if(BUILD_STANDALONE)
    add_subdirectory(platforms/standalone)
endif()

# Tools (sample loader utility, etc.)
add_subdirectory(tools)

# DSP library (static, no dynamic allocation)
add_library(dsp STATIC
    core/dsp/oscillator.c
    core/dsp/envelope.c
    core/dsp/filter.c
    core/dsp/drum_synth.c
)

# Include directories for DSP headers
target_include_directories(dsp PUBLIC ${CMAKE_SOURCE_DIR}/core/dsp)

# Installation (for use by other components)
install(TARGETS dsp ARCHIVE DESTINATION lib)
install(FILES 
    core/dsp/oscillator.h
    core/dsp/envelope.h
    core/dsp/filter.h
    core/dsp/drum_synth.h
    DESTINATION include/dsp
)
