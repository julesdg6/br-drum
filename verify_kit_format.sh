#!/bin/bash
# Verification script for Kit Interchange Format and Parameter Metadata System

echo "=== BR-DRUM Kit Format Implementation Verification ==="
echo ""

# Check that all required files exist
echo "1. Checking file existence..."
files=(
    "core/state/parameter_metadata.h"
    "core/state/parameter_metadata.c"
    "core/state/kit_format.h"
    "core/state/kit_format.c"
    "core/state/compatibility_report.h"
    "core/state/compatibility_report.c"
    "tests/test_parameter_metadata.c"
    "tests/test_kit_format.c"
    "tests/test_compatibility_report.c"
)

cd /home/julesd/Work/BR-Drum
for file in "${files[@]}"; do
    if [ -f "$file" ]; then
        echo "  ✓ $file exists"
    else
        echo "  ✗ $file MISSING"
        exit 1
    fi
done

echo ""
echo "2. Checking build integration..."
if grep -q "test_parameter_metadata" tests/CMakeLists.txt && \
   grep -q "test_kit_format" tests/CMakeLists.txt && \
   grep -q "test_compatibility_report" tests/CMakeLists.txt; then
    echo "  ✓ Tests integrated into CMakeLists.txt"
else
    echo "  ✗ Tests not properly integrated"
    exit 1
fi

echo ""
echo "3. Running all tests..."
cd build
if ctest --output-on-failure > /tmp/test_output.txt 2>&1; then
    echo "  ✓ All tests passed"
    tail -5 /tmp/test_output.txt
else
    echo "  ✗ Some tests failed"
    cat /tmp/test_output.txt
    exit 1
fi

echo ""
echo "4. Verifying key features..."

# Check parameter metadata features
if grep -q "BR_DRUM_PARAM_ID_MAX_LEN" ../core/state/parameter_metadata.h && \
   grep -q "br_drum_param_registry_create" ../core/state/parameter_metadata.h && \
   grep -q "br_drum_param_apply_scaling" ../core/state/parameter_metadata.h; then
    echo "  ✓ Parameter metadata API complete"
else
    echo "  ✗ Parameter metadata API incomplete"
    exit 1
fi

# Check kit format features
if grep -q "br_drum_kit_serialize_json" ../core/state/kit_format.h && \
   grep -q "br_drum_kit_serialize_binary" ../core/state/kit_format.h && \
   grep -q "BR_DRUM_KIT_BINARY_MAGIC" ../core/state/kit_format.h; then
    echo "  ✓ Kit format API complete (JSON + binary)"
else
    echo "  ✗ Kit format API incomplete"
    exit 1
fi

# Check compatibility report features
if grep -q "br_drum_compat_check_kit" ../core/state/compatibility_report.h && \
   grep -q "BR_DRUM_COMPAT_FULL" ../core/state/compatibility_report.h && \
   grep -q "br_drum_compat_format_report" ../core/state/compatibility_report.h; then
    echo "  ✓ Compatibility report API complete"
else
    echo "  ✗ Compatibility report API incomplete"
    exit 1
fi

echo ""
echo "5. Checking documentation..."
if [ -f "../docs/KIT_FORMAT_IMPLEMENTATION.md" ]; then
    echo "  ✓ Implementation documentation exists"
else
    echo "  ✗ Documentation missing"
    exit 1
fi

echo ""
echo "=== VERIFICATION COMPLETE ==="
echo "All requirements satisfied!"