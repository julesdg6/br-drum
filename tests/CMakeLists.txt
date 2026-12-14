# BR-DRUM Tests
# CTest-based unit and integration tests

add_executable(test_fm1_synth_control test_fm1_synth_control.c)
add_test(NAME fm1_synth_control_tests COMMAND test_fm1_synth_control)

set(DINGHY_ROOT "" CACHE PATH "Dinghy source directory for FM-1 host tests")
if(DINGHY_ROOT)
    add_executable(test_fm1_firmware test_fm1_firmware.c)
    target_compile_definitions(test_fm1_firmware PRIVATE DINGHY_HOST _POSIX_C_SOURCE=200809L)
    target_include_directories(test_fm1_firmware PRIVATE
        ${DINGHY_ROOT}/firmware/hal ${DINGHY_ROOT}/firmware/src ${DINGHY_ROOT}/firmware/gen)
    add_test(NAME fm1_firmware_tests COMMAND test_fm1_firmware)
endif()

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
    ${CMAKE_SOURCE_DIR}/core/engines/linndrum_drum.c
    ${CMAKE_SOURCE_DIR}/core/dsp/drum_synth.c
    ${CMAKE_SOURCE_DIR}/core/dsp/oscillator.c
    ${CMAKE_SOURCE_DIR}/core/dsp/envelope.c
)

target_include_directories(test_engine PRIVATE
    ${CMAKE_SOURCE_DIR}/core
)

target_link_libraries(test_engine m)

add_test(NAME engine_tests COMMAND test_engine)

# Sequencer tests
add_executable(test_sequencer test_sequencer.c
    ${CMAKE_SOURCE_DIR}/core/sequencer/pattern.c
    ${CMAKE_SOURCE_DIR}/core/sequencer/sequencer.c
    ${CMAKE_SOURCE_DIR}/core/sequencer/rhythm_generator.c
)

target_include_directories(test_sequencer PRIVATE
    ${CMAKE_SOURCE_DIR}/core
)

target_link_libraries(test_sequencer m)

add_test(NAME sequencer_tests COMMAND test_sequencer)

add_executable(test_euclidean_bjorklund test_euclidean_bjorklund.c
    ${CMAKE_SOURCE_DIR}/core/sequencer/row_sequencer.c
)

target_include_directories(test_euclidean_bjorklund PRIVATE
    ${CMAKE_SOURCE_DIR}/core/sequencer
)

add_test(NAME euclidean_bjorklund_tests COMMAND test_euclidean_bjorklund)

# FM-1 BPM Control tests (Issue #169)
add_executable(test_fm1_bpm_control test_fm1_bpm_control.c
    ${CMAKE_SOURCE_DIR}/core/sequencer/row_sequencer.c
)

target_include_directories(test_fm1_bpm_control PRIVATE
    ${CMAKE_SOURCE_DIR}/core/sequencer
    ${CMAKE_SOURCE_DIR}/platforms/fm1/firmware
)

add_test(NAME fm1_bpm_control_tests COMMAND test_fm1_bpm_control)

# Grids Mode Third Dial tests (Issue #189)
add_executable(test_grids_dial test_grids_dial.c
    ${CMAKE_SOURCE_DIR}/core/sequencer/row_sequencer.c
)

target_include_directories(test_grids_dial PRIVATE
    ${CMAKE_SOURCE_DIR}/core/sequencer
    ${CMAKE_SOURCE_DIR}/platforms/fm1/firmware
)

add_test(NAME grids_dial_tests COMMAND test_grids_dial)

# PCM Player tests
add_executable(test_pcm_player test_pcm_player.c
    ${CMAKE_SOURCE_DIR}/core/engines/pcm_player.c
    ${CMAKE_SOURCE_DIR}/core/engines/sample_loader.c
)

target_include_directories(test_pcm_player PRIVATE
    ${CMAKE_SOURCE_DIR}/core
)

target_link_libraries(test_pcm_player m)

add_test(NAME pcm_player_tests COMMAND test_pcm_player)

# LinnDrum tests
add_executable(test_linndrum test_linndrum.c
    ${CMAKE_SOURCE_DIR}/core/engines/linndrum_drum.c
    ${CMAKE_SOURCE_DIR}/core/dsp/oscillator.c
)

target_include_directories(test_linndrum PRIVATE
    ${CMAKE_SOURCE_DIR}/core
)

target_link_libraries(test_linndrum m)

add_test(NAME linndrum_tests COMMAND test_linndrum)

# TR-909 tests
add_executable(test_tr909 test_tr909.c
    ${CMAKE_SOURCE_DIR}/core/engines/tr909_drum.c
    ${CMAKE_SOURCE_DIR}/core/dsp/oscillator.c
)

target_include_directories(test_tr909 PRIVATE
    ${CMAKE_SOURCE_DIR}/core
)

target_link_libraries(test_tr909 m)

add_test(NAME tr909_tests COMMAND test_tr909)

# Enhanced multi-layer drum synth tests
add_executable(test_drum_synth test_drum_synth.c
    ${CMAKE_SOURCE_DIR}/core/dsp/drum_synth.c
    ${CMAKE_SOURCE_DIR}/core/dsp/oscillator.c
)

target_include_directories(test_drum_synth PRIVATE
    ${CMAKE_SOURCE_DIR}/core
)

target_link_libraries(test_drum_synth m)

add_test(NAME drum_synth_tests COMMAND test_drum_synth)

add_executable(test_kit_processing test_kit_processing.c
    ${CMAKE_SOURCE_DIR}/core/dsp/kit_processing.c
)

target_include_directories(test_kit_processing PRIVATE
    ${CMAKE_SOURCE_DIR}/core/dsp
)

add_test(NAME kit_processing_tests COMMAND test_kit_processing)

# Korg Volca Drum emulation tests (Issue #204)
add_executable(test_volca_kit test_volca_kit.c)
add_test(NAME volca_kit_tests COMMAND test_volca_kit)

# Mixer and Effects tests
add_executable(test_mixer_effects test_mixer_effects.c
    ${CMAKE_SOURCE_DIR}/core/mixer/mixer.c
    ${CMAKE_SOURCE_DIR}/core/mixer/master_bus.c
    ${CMAKE_SOURCE_DIR}/core/effects/effects.c
)

target_include_directories(test_mixer_effects PRIVATE
    ${CMAKE_SOURCE_DIR}/core
)

# FM-1 Mixer Controls tests (Issue #196)
add_executable(test_mixer test_mixer.c
    ${CMAKE_SOURCE_DIR}/platforms/fm1/firmware/mixer.c
)

target_include_directories(test_mixer PRIVATE
    ${CMAKE_SOURCE_DIR}/platforms/fm1/firmware
)

add_test(NAME fm1_mixer_tests COMMAND test_mixer)

target_link_libraries(test_mixer_effects m)

add_test(NAME mixer_effects_tests COMMAND test_mixer_effects)

# Parameter Metadata tests
add_executable(test_parameter_metadata test_parameter_metadata.c
    ${CMAKE_SOURCE_DIR}/core/state/parameter_metadata.c
)

target_include_directories(test_parameter_metadata PRIVATE
    ${CMAKE_SOURCE_DIR}/core
    ${CMAKE_SOURCE_DIR}/core/state
)

target_link_libraries(test_parameter_metadata m)

add_test(NAME parameter_metadata_tests COMMAND test_parameter_metadata)

# Kit Format tests
add_executable(test_kit_format test_kit_format.c
    ${CMAKE_SOURCE_DIR}/core/state/kit_format.c
    ${CMAKE_SOURCE_DIR}/core/state/parameter_metadata.c
    ${CMAKE_SOURCE_DIR}/core/sequencer/pattern.c
)

target_include_directories(test_kit_format PRIVATE
    ${CMAKE_SOURCE_DIR}/core
    ${CMAKE_SOURCE_DIR}/core/state
)

target_link_libraries(test_kit_format m)

add_test(NAME kit_format_tests COMMAND test_kit_format)

# Compatibility Report tests
add_executable(test_compatibility_report test_compatibility_report.c
    ${CMAKE_SOURCE_DIR}/core/state/compatibility_report.c
    ${CMAKE_SOURCE_DIR}/core/state/kit_format.c
    ${CMAKE_SOURCE_DIR}/core/state/parameter_metadata.c
    ${CMAKE_SOURCE_DIR}/core/sequencer/pattern.c
)

target_include_directories(test_compatibility_report PRIVATE
    ${CMAKE_SOURCE_DIR}/core
    ${CMAKE_SOURCE_DIR}/core/state
)

target_link_libraries(test_compatibility_report m)

add_test(NAME compatibility_report_tests COMMAND test_compatibility_report)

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