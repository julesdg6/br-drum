#!/bin/bash
# BR-DRUM Standalone Benchmark Script

echo "BR-DRUM Standalone Performance Benchmark"
echo "========================================="
echo ""

BINARY="/home/julesd/Work/BR-Drum/build/bin/br-standalone"
OUTPUT_DIR="/tmp/br-drum-benchmark"
mkdir -p "$OUTPUT_DIR"

# Test 1: Basic rendering at different BPMs
echo "Test 1: Rendering at various BPMs"
for bpm in 60 90 120 150 180; do
    echo "  BPM: $bpm"
    time $BINARY --render "$OUTPUT_DIR/bench_${bpm}.wav" --bpm $bpm > /dev/null 2>&1
done
echo ""

# Test 2: Multiple renders (stress test)
echo "Test 2: Stress test (10 consecutive renders)"
time (for i in {1..10}; do
    $BINARY --render "$OUTPUT_DIR/stress_${i}.wav" --bpm 120 > /dev/null 2>&1
done)
echo ""

# Test 3: Memory usage check
echo "Test 3: Memory footprint"
/usr/bin/time -v $BINARY --render "$OUTPUT_DIR/memory_test.wav" --bpm 120 2>&1 | grep -E "(Maximum resident|Elapsed)"
echo ""

echo "Benchmark complete!"
echo "Output files in: $OUTPUT_DIR"
ls -lh "$OUTPUT_DIR"/*.wav | wc -l
echo "WAV files generated"
