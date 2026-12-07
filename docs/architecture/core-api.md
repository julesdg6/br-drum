# BR-DRUM Core API (Platform-Independent)

## Overview

The BR-DRUM core library provides a platform-independent DSP and sequencing engine. All platform-specific functionality is implemented through adapters in `platforms/<target>/`.

## Data Types

```c
typedef struct br_drum_voice_s br_drum_voice_t;
typedef struct br_drum_kit_s br_drum_kit_t;
typedef struct br_drum_pattern_s br_drum_pattern_t;
typedef struct br_drum_engine_s br_drum_engine_t;
```

## Engine Interface

### Creation and Destruction

```c
br_drum_engine_t* br_drum_engine_create(void);
void br_drum_engine_destroy(br_drum_engine_t* engine);
```

### Audio Processing

```c
void br_drum_engine_process(br_drum_engine_t* engine, float** outputs, int num_samples);
```

**Parameters:**
- `engine`: Engine instance
- `outputs`: Array of output buffers (stereo = 2 buffers)
- `num_samples`: Number of samples to process

**Constraints:**
- Must not allocate memory during processing
- Must complete within audio callback deadline (typically < 2ms for 64 samples at 44.1kHz)

## Voice Triggering

### MIDI Note Input

```c
void br_drum_trigger_note(br_drum_engine_t* engine, int note, float velocity);
```

**Parameters:**
- `note`: MIDI note number (35-81 for GM drum kit)
- `velocity`: Velocity (0.0-1.0)

### Kit Piece Input

```c
void br_drum_trigger_kit_piece(br_drum_engine_t* engine, int kit_id, int piece_id, float velocity);
```

**Parameters:**
- `kit_id`: Kit identifier
- `piece_id`: Piece within kit (kick, snare, etc.)
- `velocity`: Velocity (0.0-1.0)

## Kit Management

### Loading and Saving

```c
br_drum_kit_t* br_drum_kit_load_from_json(const char* json_path);
void br_drum_kit_save_to_json(br_drum_kit_t* kit, const char* json_path);
void br_drum_kit_destroy(br_drum_kit_t* kit);
```

### Kit Queries

```c
int br_drum_kit_get_num_pieces(br_drum_kit_t* kit);
const char* br_drum_kit_get_piece_name(br_drum_kit_t* kit, int piece_id);
int br_drum_kit_get_piece_midi_note(br_drum_kit_t* kit, int piece_id);
```

## Sequencing

### Pattern Management

```c
br_drum_pattern_t* br_drum_pattern_create(int num_steps);
void br_drum_pattern_destroy(br_drum_pattern_t* pattern);
void br_drum_pattern_set_step(br_drum_pattern_t* pattern, int step, int piece, int velocity);
int br_drum_pattern_get_step(br_drum_pattern_t* pattern, int step, int piece);
```

### Sequencer Control

```c
void br_drum_sequencer_start(br_drum_engine_t* engine, br_drum_pattern_t* pattern, float bpm);
void br_drum_sequencer_stop(br_drum_engine_t* engine);
void br_drum_sequencer_process(br_drum_engine_t* engine, float** outputs, int num_samples);
```

## State Serialization

```c
int br_drum_engine_save_state(br_drum_engine_t* engine, void** buffer, int* size);
int br_drum_engine_load_state(br_drum_engine_t* engine, const void* buffer, int size);
```

## Parameter System

### Parameter Definition

```c
typedef struct {
    const char* id;           // Stable identifier (e.g., "kick_808.decay")
    const char* name;         // Display name
    const char* description;  // Help text
    float min_value;
    float max_value;
    float default_value;
    const char* unit;         // "Hz", "ms", "dB", etc.
    float scaling_curve;      // 0=linear, 1=logarithmic, 2=exponential
    float step_size;          // Minimum increment
    int automation_support;   // 0=no, 1=yes
} br_drum_parameter_t;
```

### Parameter Access

```c
const br_drum_parameter_t* br_drum_engine_get_parameter(br_drum_engine_t* engine, const char* param_id);
float br_drum_engine_get_param_value(br_drum_engine_t* engine, const char* param_id);
void br_drum_engine_set_param_value(br_drum_engine_t* engine, const char* param_id, float value);
```

## Platform Capability Profiles

The core supports configurable resource profiles:

```c
typedef enum {
    BR_DRUM_PROFILE_EMBEDDED,  // FM-1: limited RAM, fixed voice pool, no dynamic allocation
    BR_DRUM_PROFILE_NATIVE     // Linux/Zynthian: increased polyphony, larger samples
} br_drum_profile_t;

void br_drum_engine_set_profile(br_drum_engine_t* engine, br_drum_profile_t profile);
```

## MIDI Event Processing

```c
typedef struct {
    int type;           // BR_MIDI_NOTE_ON, BR_MIDI_NOTE_OFF, BR_MIDI_CC, etc.
    int channel;        // MIDI channel (0-15)
    int data1;          // Note number or CC number
    int data2;          // Velocity or CC value
} br_midi_event_t;

void br_drum_engine_process_midi(br_drum_engine_t* engine, const br_midi_event_t* event);
```

## Thread Safety

- All functions are thread-safe except `br_drum_engine_process()`
- Audio processing must occur in a single real-time thread
- Parameter changes can occur from any thread (use atomic operations internally)

## Memory Management

- Engine creation allocates all memory upfront
- No dynamic allocation during audio processing
- Kit and pattern loading may allocate memory (call before audio starts)
- All allocations use platform-provided malloc/free (adapters must provide these)

## Error Handling

All functions return error codes:

```c
typedef enum {
    BR_DRUM_SUCCESS = 0,
    BR_DRUM_ERROR_INVALID_PARAM,
    BR_DRUM_ERROR_OUT_OF_MEMORY,
    BR_DRUM_ERROR_VOICE_STEAL,
    BR_DRUM_ERROR_FILE_NOT_FOUND,
    BR_DRUM_ERROR_PARSE_ERROR
} br_drum_error_t;
```

## Example Usage

```c
// Create engine
br_drum_engine_t* engine = br_drum_engine_create();
br_drum_engine_set_profile(engine, BR_DRUM_PROFILE_NATIVE);

// Load kit
br_drum_kit_t* kit = br_drum_kit_load_from_json("assets/kits/tr808_basic.json");
// ... apply kit to engine ...

// Create pattern
br_drum_pattern_t* pattern = br_drum_pattern_create(16);
br_drum_pattern_set_step(pattern, 0, 0, 127);  // Kick on step 0
br_drum_pattern_set_step(pattern, 4, 1, 127);  // Snare on step 4

// Start sequencer
br_drum_sequencer_start(engine, pattern, 120.0f);

// Audio callback (called by platform adapter)
float buffer[64];
float* outputs[1] = {buffer};
br_drum_engine_process(engine, outputs, 64);

// Cleanup
br_drum_sequencer_stop(engine);
br_drum_pattern_destroy(pattern);
br_drum_kit_destroy(kit);
br_drum_engine_destroy(engine);
```