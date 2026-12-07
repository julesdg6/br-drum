# BR-DRUM Tests
# CTest-based unit and integration tests

# DSP primitives tests
add_executable(test_dsp test_dsp.c
    ${CMAKE_SOURCE_DIR}/core/dsp/oscillator.c
    ${CMAKE_SOURCE_DIR}/core/dsp/envelope.c
    ${CMAKE_SOURCE_DIR}/core/dsp/filter.c
)

target_include_directories(test_dsp PRIVATE
    ${CMAKE_SOURCE_DIR}/core
)

target_link_libraries(test_dsp m)

add_test(NAME dsp_tests COMMAND test_dsp)

# Engine tests
add_executable(test_engine test_engine.c
    ${CMAKE_SOURCE_DIR}/core/engines/engine.c
    ${CMAKE_SOURCE_DIR}/core/engines/analogue_drum.c
    ${CMAKE_SOURCE_DIR}/core/dsp/oscillator.c
    ${CMAKE_SOURCE_DIR}/core/dsp/envelope.c
)

target_include_directories(test_engine PRIVATE
    ${CMAKE_SOURCE_DIR}/core
)

target_link_libraries(test_engine m)

add_test(NAME engine_tests COMMAND test_engine)

# Smoke test to verify build system works
file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/smoke_test.c "
#include <stdio.h>
int main(void) {
    printf(\"BR-DRUM build system OK\\n\");
    return 0;
}
")

add_executable(smoke_test ${CMAKE_CURRENT_BINARY_DIR}/smoke_test.c)
target_link_libraries(smoke_test br-drum-core)
add_test(NAME smoke_test COMMAND smoke_test)