#!/bin/bash
# BR-DRUM Standalone Utility Test Script

set -e  # Exit on error

BINARY="/home/julesd/Work/BR-Drum/build/bin/br-standalone"
TEST_DIR="/tmp/br-drum-tests"
mkdir -p "$TEST_DIR"

echo "========================================="
echo "BR-DRUM Standalone Utility Test Suite"
echo "========================================="
echo ""

# Test 1: Help output
echo "Test 1: Help output"
$BINARY --help > /dev/null && echo "✓ PASS" || echo "✗ FAIL"
echo ""

# Test 2: Basic WAV rendering
echo "Test 2: Basic WAV rendering"
$BINARY --render "$TEST_DIR/test_basic.wav" --bpm 120 > /dev/null 2>&1
if [ -f "$TEST_DIR/test_basic.wav" ]; then
    file_type=$(file -b "$TEST_DIR/test_basic.wav")
    if [[ $file_type == *"WAVE audio"* ]]; then
        echo "✓ PASS - Valid WAV file created"
    else
        echo "✗ FAIL - Invalid WAV file"
    fi
else
    echo "✗ FAIL - WAV file not created"
fi
echo ""

# Test 3: Different BPM values
echo "Test 3: Different BPM values"
for bpm in 80 100 140 160; do
    $BINARY --render "$TEST_DIR/test_bpm_${bpm}.wav" --bpm $bpm > /dev/null 2>&1
    if [ -f "$TEST_DIR/test_bpm_${bpm}.wav" ]; then
        echo "  ✓ BPM $bpm - OK"
    else
        echo "  ✗ BPM $bpm - FAILED"
    fi
done
echo ""

# Test 4: Debug mode
echo "Test 4: Debug mode with voice visualization"
$BINARY --render "$TEST_DIR/test_debug.wav" --debug 2>&1 | grep -q "Voice Management" && echo "✓ PASS" || echo "✗ FAIL"
echo ""

# Test 5: Volume control
echo "Test 5: Volume control"
$BINARY --render "$TEST_DIR/test_volume.wav" --volume 0.5 > /dev/null 2>&1
if [ -f "$TEST_DIR/test_volume.wav" ]; then
    echo "✓ PASS"
else
    echo "✗ FAIL"
fi
echo ""

# Test 6: MIDI input mode (non-interactive)
echo "Test 6: MIDI input mode startup"
echo "quit" | $BINARY --midi-input 2>&1 | grep -q "MIDI input mode" && echo "✓ PASS" || echo "✗ FAIL"
echo ""

# Test 7: Error handling - invalid BPM
echo "Test 7: Error handling - invalid BPM"
$BINARY --render "$TEST_DIR/test_invalid.wav" --bpm 500 2>&1 | grep -q "Error: BPM must be between" && echo "✓ PASS" || echo "✗ FAIL"
echo ""

# Test 8: Error handling - invalid volume
echo "Test 8: Error handling - invalid volume"
$BINARY --render "$TEST_DIR/test_invalid2.wav" --volume 1.5 2>&1 | grep -q "Error: Volume must be between" && echo "✓ PASS" || echo "✗ FAIL"
echo ""

# Summary
echo "========================================="
echo "Test Summary"
echo "========================================="
total_files=$(ls -1 "$TEST_DIR"/*.wav 2>/dev/null | wc -l)
echo "WAV files generated: $total_files"
echo "Test directory: $TEST_DIR"
echo ""
echo "All tests completed!"
