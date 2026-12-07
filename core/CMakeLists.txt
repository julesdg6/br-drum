# BR-DRUM Core Library
# Static library containing shared DSP, engines, instruments, sequencer, mixer, effects, state, and MIDI code.

file(GLOB_RECURSE CORE_SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/core_stub.c
    ${CMAKE_CURRENT_SOURCE_DIR}/dsp/*.c
    ${CMAKE_CURRENT_SOURCE_DIR}/engines/*.c
    ${CMAKE_CURRENT_SOURCE_DIR}/instruments/*.c
    ${CMAKE_CURRENT_SOURCE_DIR}/sequencer/*.c
    ${CMAKE_CURRENT_SOURCE_DIR}/mixer/*.c
    ${CMAKE_CURRENT_SOURCE_DIR}/effects/*.c
    ${CMAKE_CURRENT_SOURCE_DIR}/state/*.c
    ${CMAKE_CURRENT_SOURCE_DIR}/midi/*.c
)

# Create static library
add_library(br-drum-core STATIC ${CORE_SOURCES})

# Public include directory for platform adapters
target_include_directories(br-drum-core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# Link math library (required for DSP operations on Linux)
target_link_libraries(br-drum-core PUBLIC m)

# Group sources in IDE
source_group("dsp" FILES ${CMAKE_CURRENT_SOURCE_DIR}/dsp/*.c)
source_group("engines" FILES ${CMAKE_CURRENT_SOURCE_DIR}/engines/*.c)
source_group("instruments" FILES ${CMAKE_CURRENT_SOURCE_DIR}/instruments/*.c)
source_group("sequencer" FILES ${CMAKE_CURRENT_SOURCE_DIR}/sequencer/*.c)
source_group("mixer" FILES ${CMAKE_CURRENT_SOURCE_DIR}/mixer/*.c)
source_group("effects" FILES ${CMAKE_CURRENT_SOURCE_DIR}/effects/*.c)
source_group("state" FILES ${CMAKE_CURRENT_SOURCE_DIR}/state/*.c)
source_group("midi" FILES ${CMAKE_CURRENT_SOURCE_DIR}/midi/*.c)