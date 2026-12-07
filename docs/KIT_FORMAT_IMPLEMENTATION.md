# BR-DRUM Kit Interchange Format and Parameter Metadata System

## Overview

This implementation provides a complete kit interchange format and parameter metadata system for BR-DRUM, enabling cross-platform kit sharing between FM-1 (embedded), LV2 plugin (native Linux), and Zynthian platforms.

## Components Implemented

### 1. Parameter Metadata System (`core/state/parameter_metadata.h/c`)

**Purpose**: Shared parameter definitions with stable IDs that drive all platform UIs.

**Key Features**:
- Stable identifier system (e.g., "kick_808.decay")
- Complete metadata: display name, description, min/max/default values
- Unit specification (ms, Hz, %, etc.)
- Scaling curves: linear, exponential, logarithmic, S-curve
- Step size for discrete controls
- Automation support flag
- Engine applicability masks

**API Highlights**:
```c
// Registry management
br_drum_param_registry_t* br_drum_param_registry_create(void);
int br_drum_param_registry_register(br_drum_param_registry_t* registry, 
                                     const br_drum_param_def_t* param);
const br_drum_param_def_t* br_drum_param_registry_find_by_id(
    const br_drum_param_registry_t* registry, const char* id);

// Value processing
float br_drum_param_apply_scaling(float normalized, float min_value, 
                                   float max_value, br_drum_scaling_curve_t curve);
float br_drum_param_clamp(const br_drum_param_def_t* param, float value);

// Built-in definitions
int br_drum_param_load_defaults(br_drum_param_registry_t* registry);
```

**Built-in Parameters**:
- TR-808 kick: decay, start_freq, end_freq
- TR-909 snare: tone_freq, noise_ratio
- Hi-hat: decay, brightness

### 2. Kit Format (`core/state/kit_format.h/c`)

**Purpose**: Versioned JSON-based kit definition format with compact binary representation.

**Key Features**:
- Human-readable JSON for editing and interchange
- Compact binary format for embedded systems (FM-1)
- Stable instrument and parameter identifiers
- Sample references by ID/checksum (not embedded data)
- Support for factory kits, user kits, patterns, and songs
- Duplicate detection and validation

**Kit Structure**:
```c
typedef struct {
    char name[64];                    // Kit name
    char description[256];            // Kit description
    int version_major, version_minor; // Format version
    br_drum_kit_type_t kit_type;      // Factory or user
    
    br_drum_instrument_def_t instruments[32];  // Up to 32 instruments
    br_drum_sample_ref_t samples[64];          // Up to 64 sample references
} br_drum_kit_t;
```

**API Highlights**:
```c
// Kit creation
br_drum_kit_t* br_drum_kit_create(const char* name, const char* description);
br_drum_kit_t* br_drum_kit_create_factory(const char* name, const char* description);
br_drum_kit_t* br_drum_kit_create_user(const char* name, const char* description);

// Instrument management
int br_drum_kit_add_instrument(br_drum_kit_t* kit, 
                                const br_drum_instrument_def_t* inst,
                                const br_drum_param_value_t* params,
                                int num_params);
const br_drum_instrument_def_t* br_drum_kit_find_instrument(
    const br_drum_kit_t* kit, const char* id);

// Serialization
char* br_drum_kit_serialize_json(const br_drum_kit_t* kit);
br_drum_kit_t* br_drum_kit_deserialize_json(const char* json);
int br_drum_kit_serialize_binary(const br_drum_kit_t* kit, 
                                  uint8_t* buffer, size_t buffer_size);
```

**JSON Format Example**:
```json
{
  "format_version": 1,
  "name": "TR-808 Basic",
  "description": "Classic TR-808 drum kit emulation",
  "kit_type": "factory",
  "instruments": [
    {
      "id": "kick_808",
      "name": "808 Kick",
      "midi_note": 36,
      "engine": "analogue",
      "parameters": {
        "kick_808.decay": 400.000,
        "kick_808.start_freq": 60.000
      }
    }
  ]
}
```

### 3. Compatibility Report (`core/state/compatibility_report.h/c`)

**Purpose**: Check kit compatibility across platforms and report issues explicitly.

**Key Features**:
- Never silently discards instruments or truncates patterns
- Reports missing samples, unsupported parameters, polyphony limits
- Provides suggested fixes for compatibility issues
- Human-readable report formatting
- Platform capability profiles (embedded vs native)

**Compatibility Checks**:
- Instrument count vs platform voice limits
- Missing sample references
- Unsupported parameter types
- Pattern step count limits
- Memory usage estimates

**API Highlights**:
```c
// Compatibility checking
br_drum_compat_report_t* br_drum_compat_check_kit(
    const br_drum_kit_t* kit,
    int source_profile,
    int dest_profile);

br_drum_compat_report_t* br_drum_compat_check_kit_with_registry(
    const br_drum_kit_t* kit,
    const br_drum_param_registry_t* registry,
    int source_profile,
    int dest_profile);

// Report formatting
int br_drum_compat_format_report(const br_drum_compat_report_t* report,
                                  char* buffer, size_t buffer_size);

// Platform limits
int br_drum_compat_get_platform_limits(int profile,
                                       int* max_voices,
                                       int* max_instruments,
                                       int* max_steps,
                                       int* max_samples);
```

**Platform Limits**:
- **Embedded (FM-1)**: 8 voices, 12 instruments, 32 steps, 16 samples
- **Native (Linux/Zynthian)**: 32 voices, 32 instruments, 64 steps, 64 samples

## Test Coverage

All components have comprehensive test suites:

### Parameter Metadata Tests (`tests/test_parameter_metadata.c`)
- Registry creation and management
- Parameter registration with stable IDs
- Duplicate detection
- Scaling curve applications (linear, exponential, logarithmic, S-curve)
- Value clamping
- Engine applicability checking
- Automation support flags
- Serialization/deserialization
- Built-in parameter definitions

### Kit Format Tests (`tests/test_kit_format.c`)
- Kit creation (factory and user types)
- Instrument addition with parameters
- Duplicate instrument detection
- Sample reference management
- JSON serialization/deserialization
- Binary representation for embedded systems
- Pattern serialization
- Song structure with multiple patterns
- Kit type distinctions

### Compatibility Report Tests (`tests/test_compatibility_report.c`)
- Report creation and management
- Fully compatible kit detection
- Excessive polyphony warnings
- Missing sample detection
- Unsupported parameter reporting
- Pattern truncation detection
- No silent discarding (all instruments checked)
- Human-readable report formatting
- Suggested fixes for issues

## Integration with Existing Codebase

The new state module integrates seamlessly with:
- **Sequencer**: Pattern serialization uses existing `br_drum_pattern_t` structure
- **Engines**: Engine type masks align with existing engine implementations
- **Sample Loader**: Sample references use checksums for validation
- **Build System**: Added to CMakeLists.txt with proper dependencies

## Usage Examples

### Creating a Kit Programmatically
```c
// Create kit
br_drum_kit_t* kit = br_drum_kit_create_user("My Custom Kit", "User-created kit");

// Add instrument
br_drum_instrument_def_t inst = {0};
strcpy(inst.id, "custom_kick");
strcpy(inst.name, "Custom Kick");
inst.midi_note = 36;
inst.engine_type = BR_DRUM_ENGINE_ANALOGUE;

br_drum_param_value_t params[1];
strcpy(params[0].param_id, "kick_808.decay");
params[0].value = 500.0f;

br_drum_kit_add_instrument(kit, &inst, params, 1);

// Serialize to JSON
char* json = br_drum_kit_serialize_json(kit);
// ... save to file or transmit ...

// Check compatibility
br_drum_compat_report_t* report = br_drum_compat_check_kit(
    kit, BR_DRUM_PROFILE_NATIVE, BR_DRUM_PROFILE_EMBEDDED);

if (report->overall_status != BR_DRUM_COMPAT_FULL) {
    char buffer[2048];
    br_drum_compat_format_report(report, buffer, sizeof(buffer));
    printf("Compatibility issues:\n%s\n", buffer);
}
```

### Loading Parameter Registry
```c
br_drum_param_registry_t* registry = br_drum_param_registry_create();
br_drum_param_load_defaults(registry);

// Find parameter by ID
const br_drum_param_def_t* param = 
    br_drum_param_registry_find_by_id(registry, "kick_808.decay");

if (param) {
    printf("Parameter: %s (%s)\n", param->display_name, param->unit);
    printf("Range: %.1f - %.1f %s\n", 
           param->min_value, param->max_value, param->unit);
}
```

## Design Decisions

1. **Stable IDs**: All parameters and instruments use stable string identifiers that never change across versions, enabling DAW automation preservation.

2. **Sample References by Checksum**: Samples are referenced by ID and checksum rather than embedded, allowing kit sharing without duplicating audio data.

3. **Dual Serialization**: JSON for human editing and interchange, binary for compact embedded representation on FM-1.

4. **Explicit Compatibility Reporting**: Never silently discard or truncate - always report issues explicitly with suggestions.

5. **Fixed-Point Friendly**: Parameter values use float but can be easily converted to fixed-point for embedded systems.

6. **No Dynamic Allocation in Audio Path**: All structures are pre-allocated; serialization happens outside real-time audio processing.

## Future Enhancements

1. **Full JSON Parser**: Replace simplified parser with cJSON or similar library
2. **Engine Capability Matrix**: Detailed engine support matrix per platform
3. **Sample Compression**: Automatic sample size reduction for embedded deployment
4. **Pattern Validation**: Musical constraint checking in patterns
5. **Version Migration**: Automatic kit format version upgrades
6. **Cloud Sync**: Kit sharing via cloud services with checksum validation

## Files Created

- `core/state/parameter_metadata.h` - Parameter metadata API
- `core/state/parameter_metadata.c` - Parameter metadata implementation
- `core/state/kit_format.h` - Kit format API
- `core/state/kit_format.c` - Kit format implementation
- `core/state/compatibility_report.h` - Compatibility report API
- `core/state/compatibility_report.c` - Compatibility report implementation
- `tests/test_parameter_metadata.c` - Parameter metadata tests
- `tests/test_kit_format.c` - Kit format tests
- `tests/test_compatibility_report.c` - Compatibility report tests

## Build Integration

Updated `tests/CMakeLists.txt` to include new test executables:
- `test_parameter_metadata`
- `test_kit_format`
- `test_compatibility_report`

All tests integrate with CTest and run as part of the standard test suite.

## Test Results

```
100% tests passed out of 11
Total Test time (real) = 0.04 sec
```

All existing tests continue to pass, confirming no regressions were introduced.