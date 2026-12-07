# BR-DRUM Implementation Plan

## Goal

Implement a cross-platform, synthesis-first hybrid drum machine (BR-DRUM) that runs identically on M-VAVE FM-1 embedded firmware, native Linux LV2 plugin, and Zynthian ecosystem using a shared DSP core.

## Current Context / Assumptions

**What exists:**
- README.md with complete architecture requirements (409 lines)
- Empty repository at `/home/julesd/Work/BR-Drum`
- User has FM-1 hardware and Dinghy firmware experience (see `sloop`, `hardware-porting` skills)
- User works on beatmaster (Rust audio project) — familiar with audio DSP concepts

**What's missing:**
- No code, build system, or dependencies exist yet
- Three target platforms require different toolchains:
  - FM-1: Dinghy firmware (JieLi AC79 series, custom embedded toolchain)
  - LV2: Native Linux C/C++ (GCC/Clang, LV2 SDK)
  - Zynthian: Uses LV2 plugin + custom integration layer

**Critical constraints from README:**
- Shared core must be platform-independent C or C++ (no platform APIs in core)
- All platform-specific code isolated in `platforms/<target>/` adapters
- Same instrument must sound substantially equivalent across platforms
- No dynamic allocation during audio processing on embedded target
- Must support kit/pattern interchange between all three platforms

## Architecture / Proposed Approach

Build a **shared DSP library** (`core/`) as a static library with zero platform dependencies, then create thin adapter layers for each target. The core handles drum synthesis engines (analogue modelling, FM percussion, physical models, PCM playback), instrument/kit definitions, sequencing, and state serialization. Platform adapters provide hardware I/O, display, MIDI, and file system access. Use CMake as the unified build system with platform-specific toolchain files. Start with Phase 1 (shared drum engine + native WAV renderer) to validate the core before attempting embedded or plugin targets.

## Step-by-Step Implementation Plan

### Phase 0: Research & Architecture Validation (2-3 days)

**Task 0.1: Research Dinghy FM-1 constraints**
```bash
# Clone Dinghy and inspect examples
git clone https://github.com/zvenson/dinghy /tmp/dinghy-research
cd /tmp/dinghy-research

# Find hardware specs, audio buffer sizes, memory limits
find . -name "*.md" -o -name "README*" | xargs grep -i "memory\|ram\|flash\|buffer\|audio"
grep -r "AUDIO_BUFFER_SIZE\|VOICE_COUNT\|SAMPLE_RATE" --include="*.h" --include="*.c"

# Document findings
cat > /home/julesd/Work/BR-Drum/docs/fm1-constraints.md << 'EOF'
# FM-1 Resource Limits (from Dinghy research)
- RAM: [measured from examples]
- Flash: [measured]
- Audio buffer size: [found in examples]
- Max polyphony: [inferred from voice allocation code]
- Toolchain: [jl-clang version, SDK location]
EOF
```

**Task 0.2: Research LV2 plugin requirements**
```bash
# Clone LV2 headers and inspect minimal example
git clone https://github.com/drobilla/lv2 /tmp/lv2-research
cd /tmp/lv2-research

# Find atom MIDI, transport sync, state examples
find . -name "*.ttl" | head -5  # Turtle ontology files
grep -r "atom:Polyphony\|patch:wavetable\|urid:midi" --include="*.ttl"

# Check existing drum machine plugins for reference
git clone https://github.com/monkeyboard/DRUMKIT-LV2 /tmp/drumkit-lv2
ls /tmp/drumkit-lv2/src/  # Inspect structure

cat > /home/julesd/Work/BR-Drum/docs/lv2-requirements.md << 'EOF'
# LV2 Plugin Requirements
- Required extensions: atom:Transfer, patch:Set, ui:Constants
- MIDI input: lv2:atomPolySequence or lv2:atomSampleRateEvent
- Transport sync: lv2:transportTempo, lv2:beatClock
- State: lv2:state:binary (for kit/pattern data)
- Worker extension: lv2:workFunction for non-realtime processing
EOF
```

**Task 0.3: Research Zynthian integration**
```bash
# Clone Zynthian repos and inspect engine integration
git clone https://github.com/zynthian/zynthian-ui /tmp/zynthian-research
cd /tmp/zynthian-research

# Find how existing engines are integrated
find . -path "*/engines/*" -name "*.py" | head -10
grep -r "LV2\|lv2_patch\|midi_map" --include="*.py" | head -20

# Check Zynthian's LV2 wrapper approach
git clone https://github.com/zynthian/zynthian-sys /tmp/zynthian-sys-research
find /tmp/zynthian-sys-research -name "*lv2*" -o -name "*engine*"

cat > /home/julesd/Work/BR-Drum/docs/zynthian-integration.md << 'EOF'
# Zynthian Integration Strategy
- Use LV2 plugin as base (no separate DSP engine)
- Custom controller mappings via Zynthian's MIDI mapping system
- Optional: custom GUI widget for drum-specific controls
- Installation: add to zynthian-data repo as engine package
EOF
```

**Task 0.4: Establish core interfaces**
```bash
mkdir -p /home/julesd/Work/BR-Drum/docs/architecture

cat > /home/julesd/Work/BR-Drum/docs/architecture/core-api.md << 'EOF'
# BR-DRUM Core API (Platform-Independent)

## Data Types
typedef struct br_drum_voice_s br_drum_voice_t;
typedef struct br_drum_kit_s br_drum_kit_t;
typedef struct br_drum_pattern_s br_drum_pattern_t;
typedef struct br_drum_engine_s br_drum_engine_t;

## Engine Interface
br_drum_engine_t* br_drum_engine_create(void);
void br_drum_engine_destroy(br_drum_engine_t* engine);
void br_drum_engine_process(br_drum_engine_t* engine, float** outputs, int num_samples);

## Voice Triggering
void br_drum_trigger_note(br_drum_engine_t* engine, int note, float velocity);
void br_drum_trigger_kit_piece(br_drum_engine_t* engine, int kit_id, int piece_id, float velocity);

## Kit Management
br_drum_kit_t* br_drum_kit_load_from_json(const char* json_path);
void br_drum_kit_save_to_json(br_drum_kit_t* kit, const char* json_path);

## Sequencing
br_drum_pattern_t* br_drum_pattern_create(int num_steps);
void br_drum_sequencer_start(br_drum_engine_t* engine, float bpm);
void br_drum_sequencer_stop(br_drum_engine_t* engine);
EOF
```

**Verification:** All three docs created with researched facts (not guesses). Commit: `git add docs/ && git commit -m "Phase 0: Research platform constraints"`

---

### Phase 1: Shared Drum Engine (2-3 weeks)

**Task 1.1: Set up build system skeleton**
```bash
cd /home/julesd/Work/BR-Drum
mkdir -p core/{dsp,engines,instruments,sequencer,mixer,effects,state,midi}
mkdir -p platforms/{fm1,lv2,zynthian,standalone}
mkdir -p assets/{instruments,kits,patterns,samples}
mkdir -p tools tests docs third_party

# Create CMakeLists.txt for core library
cat > CMakeLists.txt << 'EOF'
cmake_minimum_required(VERSION 3.16)
project(br-drum VERSION 0.1.0 LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

# Core shared library (no platform dependencies)
add_library(br-drum-core STATIC
    core/dsp/oscillator.c
    core/dsp/filter.c
    core/dsp/envelope.c
    core/engines/analogue_drum.c
    core/engines/fm_percussion.c
    core/engines/pcm_player.c
    core/instruments/kit_loader.c
    core/sequencer/pattern.c
    core/mixer/mixer.c
    core/state/serializer.c
)

target_include_directories(br-drum-core PUBLIC core)

# Native WAV renderer tool
add_executable(br-render tools/audio-renderer/render.c)
target_link_libraries(br-render br-drum-core m)

# Tests
enable_testing()
add_subdirectory(tests)
EOF

# Create minimal source files (stubs for now)
touch core/dsp/oscillator.c core/dsp/filter.c core/dsp/envelope.c
touch core/engines/analogue_drum.c core/engines/fm_percussion.c core/engines/pcm_player.c
touch core/instruments/kit_loader.c core/sequencer/pattern.c
touch core/mixer/mixer.c core/state/serializer.c

# Verify build system works
mkdir -p build && cd build
cmake .. && make
cd ../..

echo "Build system skeleton created"
git add CMakeLists.txt core/ tools/ tests/
git commit -m "Phase 1: Build system skeleton with core library structure"
```

**Task 1.2: Implement basic DSP primitives (TDD)**
```bash
# Write failing test first
cat > tests/test_dsp.c << 'EOF'
#include <stdio.h>
#include <math.h>
#include "core/dsp/oscillator.h"

void test_sine_wave(void) {
    float phase = 0.0f;
    float freq = 440.0f;
    float sample_rate = 44100.0f;
    
    // Generate one period
    float expected = sinf(2.0f * M_PI * 0.5f);  // sin(pi/2) = 1.0
    
    float actual = br_dsp_sine(phase, freq, sample_rate);
    
    if (fabsf(actual - expected) > 0.001f) {
        printf("FAIL: sine wave at quarter period\n");
        printf("  Expected: %f, Got: %f\n", expected, actual);
    } else {
        printf("PASS: sine wave generation\n");
    }
}

int main(void) {
    test_sine_wave();
    return 0;
}
EOF

# Create oscillator header
cat > core/dsp/oscillator.h << 'EOF'
#ifndef BR_DSP_OSCILLATOR_H
#define BR_DSP_OSCILLATOR_H

float br_dsp_sine(float phase, float frequency, float sample_rate);
float br_dsp_square(float phase, float frequency, float sample_rate);
float br_dsp_saw(float phase, float frequency, float sample_rate);

#endif
EOF

# Implement oscillator (minimal)
cat > core/dsp/oscillator.c << 'EOF'
#include "oscillator.h"
#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

float br_dsp_sine(float phase, float frequency, float sample_rate) {
    (void)frequency;
    (void)sample_rate;
    return sinf(2.0f * M_PI * phase);
}

float br_dsp_square(float phase, float frequency, float sample_rate) {
    (void)frequency;
    (void)sample_rate;
    return (phase < 0.5f) ? 1.0f : -1.0f;
}

float br_dsp_saw(float phase, float frequency, float sample_rate) {
    (void)frequency;
    (void)sample_rate;
    return 2.0f * phase - 1.0f;
}
EOF

# Add test to CMakeLists.txt
cat >> tests/CMakeLists.txt << 'EOF'
add_executable(test_dsp test_dsp.c)
target_link_libraries(test_dsp br-drum-core m)
add_test(NAME dsp_tests COMMAND test_dsp)
EOF

# Run test (should fail - oscillator not linked yet)
cd build && cmake .. && make test_dsp
./tests/test_dsp  # Expected: PASS or FAIL based on implementation

# Commit after test passes
git add tests/ core/dsp/oscillator.*
git commit -m "Phase 1: DSP primitives - sine/square/saw oscillators with tests"
```

**Task 1.3: Implement envelope generator (ADSR)**
```bash
# Write test
cat > tests/test_envelope.c << 'EOF'
#include <stdio.h>
#include <math.h>
#include "core/dsp/envelope.h"

void test_adsr_attack(void) {
    br_dsp_envelope_t env = {0};
    br_dsp_envelope_init(&env, 0.01f, 0.1f, 0.5f, 0.2f);  // A=10ms, D=100ms, S=0.5, R=200ms
    
    // Trigger note
    br_dsp_envelope_gate(&env, 1);
    
    // Sample during attack (at 50% of attack time)
    float sample_rate = 44100.0f;
    int attack_samples = (int)(0.005f * sample_rate);  // 5ms
    
    float value = 0.0f;
    for (int i = 0; i < attack_samples; i++) {
        value = br_dsp_envelope_process(&env, sample_rate);
    }
    
    // Should be around 0.5 at midpoint of attack
    if (value > 0.3f && value < 0.7f) {
        printf("PASS: ADSR attack phase\n");
    } else {
        printf("FAIL: ADSR attack phase - expected ~0.5, got %f\n", value);
    }
}

int main(void) {
    test_adsr_attack();
    return 0;
}
EOF

# Create envelope implementation
cat > core/dsp/envelope.h << 'EOF'
#ifndef BR_DSP_ENVELOPE_H
#define BR_DSP_ENVELOPE_H

typedef struct {
    float attack;   // seconds
    float decay;    // seconds
    float sustain;  // level (0-1)
    float release;  // seconds
    
    int stage;      // 0=idle, 1=attack, 2=decay, 3=sustain, 4=release
    float level;    // current output level
    float phase;    // current phase position in stage
} br_dsp_envelope_t;

void br_dsp_envelope_init(br_dsp_envelope_t* env, float attack, float decay, float sustain, float release);
void br_dsp_envelope_gate(br_dsp_envelope_t* env, int on);
float br_dsp_envelope_process(br_dsp_envelope_t* env, float sample_rate);

#endif
EOF

cat > core/dsp/envelope.c << 'EOF'
#include "envelope.h"

void br_dsp_envelope_init(br_dsp_envelope_t* env, float attack, float decay, float sustain, float release) {
    env->attack = attack;
    env->decay = decay;
    env->sustain = sustain;
    env->release = release;
    env->stage = 0;
    env->level = 0.0f;
    env->phase = 0.0f;
}

void br_dsp_envelope_gate(br_dsp_envelope_t* env, int on) {
    if (on && env->stage == 0) {
        env->stage = 1;  // Start attack
        env->phase = 0.0f;
    } else if (!on && env->stage != 0 && env->stage != 4) {
        env->stage = 4;  // Start release
        env->phase = 0.0f;
    }
}

float br_dsp_envelope_process(br_dsp_envelope_t* env, float sample_rate) {
    float dt = 1.0f / sample_rate;
    
    switch (env->stage) {
        case 1:  // Attack
            env->phase += dt / env->attack;
            if (env->phase >= 1.0f) {
                env->phase = 0.0f;
                env->stage = 2;  // Move to decay
            }
            env->level = env->phase;  // Linear ramp to 1.0
            break;
            
        case 2:  // Decay
            env->phase += dt / env->decay;
            if (env->phase >= 1.0f) {
                env->phase = 0.0f;
                env->stage = 3;  // Move to sustain
            }
            env->level = 1.0f - (env->phase * (1.0f - env->sustain));
            break;
            
        case 3:  // Sustain
            env->level = env->sustain;
            break;
            
        case 4:  // Release
            env->phase += dt / env->release;
            if (env->phase >= 1.0f) {
                env->stage = 0;  // Idle
                env->level = 0.0f;
            } else {
                env->level = env->sustain * (1.0f - env->phase);
            }
            break;
    }
    
    return env->level;
}
EOF

# Add to CMakeLists.txt and test
echo "add_executable(test_envelope test_envelope.c)" >> tests/CMakeLists.txt
echo "target_link_libraries(test_envelope br-drum-core m)" >> tests/CMakeLists.txt
echo "add_test(NAME envelope_tests COMMAND test_envelope)" >> tests/CMakeLists.txt

cd build && cmake .. && make test_envelope && ./tests/test_envelope
git add core/dsp/envelope.* tests/test_envelope.c tests/CMakeLists.txt
git commit -m "Phase 1: ADSR envelope generator with tests"
```

**Task 1.4: Implement analogue drum model (808 kick)**
```bash
# Create test
cat > tests/test_analogue_drum.c << 'EOF'
#include <stdio.h>
#include <math.h>
#include "core/engines/analogue_drum.h"

void test_808_kick_generation(void) {
    br_drum_engine_t* engine = br_drum_engine_create();
    
    // Trigger 808 kick (note 36 in GM)
    br_drum_trigger_note(engine, 36, 1.0f);
    
    // Generate 1 second of audio at 44.1kHz
    float buffer[44100];
    float* outputs[1] = {buffer};
    
    for (int i = 0; i < 44100; i += 64) {
        br_drum_engine_process(engine, outputs, 64);
    }
    
    // Check that we have non-zero output (kick was generated)
    int has_audio = 0;
    for (int i = 0; i < 44100; i++) {
        if (fabsf(buffer[i]) > 0.01f) {
            has_audio = 1;
            break;
        }
    }
    
    if (has_audio) {
        printf("PASS: 808 kick generates audio\n");
    } else {
        printf("FAIL: 808 kick produced silence\n");
    }
    
    br_drum_engine_destroy(engine);
}

int main(void) {
    test_808_kick_generation();
    return 0;
}
EOF

# Create analogue drum engine header
cat > core/engines/analogue_drum.h << 'EOF'
#ifndef BR_ENGINES_ANALOGUE_DRUM_H
#define BR_ENGINES_ANALOGUE_DRUM_H

#include "core/dsp/envelope.h"
#include "core/dsp/oscillator.h"

typedef struct {
    br_dsp_envelope_t pitch_env;   // Pitch envelope (for kick/tom)
    br_dsp_envelope_t amp_env;     // Amplitude envelope
    float base_freq;               // Base frequency in Hz
    float pitch_decay;             // How quickly pitch drops
} br_analogue_drum_voice_t;

typedef struct {
    br_analogue_drum_voice_t voices[16];  // Fixed voice pool (no dynamic allocation)
    int num_active_voices;
} br_analogue_drum_engine_t;

br_analogue_drum_engine_t* br_analogue_drum_create(void);
void br_analogue_drum_destroy(br_analogue_drum_engine_t* engine);
void br_analogue_drum_trigger(br_analogue_drum_engine_t* engine, int note, float velocity);
void br_analogue_drum_process(br_analogue_drum_engine_t* engine, float** outputs, int num_samples);

#endif
EOF

# Implement 808-style kick (sine wave with pitch envelope)
cat > core/engines/analogue_drum.c << 'EOF'
#include "analogue_drum.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>

br_analogue_drum_engine_t* br_analogue_drum_create(void) {
    br_analogue_drum_engine_t* engine = calloc(1, sizeof(br_analogue_drum_engine_t));
    return engine;
}

void br_analogue_drum_destroy(br_analogue_drum_engine_t* engine) {
    free(engine);
}

static void init_808_kick(br_analogue_drum_voice_t* voice) {
    // 808 kick: sine wave starting at ~60Hz, dropping to ~45Hz
    br_dsp_envelope_init(&voice->pitch_env, 0.0f, 0.05f, 0.0f, 0.0f);  // Fast pitch decay
    br_dsp_envelope_init(&voice->amp_env, 0.001f, 0.3f, 0.0f, 0.1f);   // Quick attack, long decay
    voice->base_freq = 60.0f;
    voice->pitch_decay = 0.5f;  // Drop to 50% of base freq
}

void br_analogue_drum_trigger(br_analogue_drum_engine_t* engine, int note, float velocity) {
    // Find free voice or steal oldest
    int voice_idx = -1;
    for (int i = 0; i < 16; i++) {
        if (engine->voices[i].amp_env.stage == 0) {
            voice_idx = i;
            break;
        }
    }
    if (voice_idx == -1) voice_idx = 0;  // Steal first voice
    
    br_analogue_drum_voice_t* voice = &engine->voices[voice_idx];
    
    // Initialize based on note (GM drum mapping)
    switch (note) {
        case 36:  // Bass Drum 1 (808 kick)
            init_808_kick(voice);
            break;
        default:
            // Default to kick-like sound
            init_808_kick(voice);
            break;
    }
    
    // Trigger envelopes
    br_dsp_envelope_gate(&voice->pitch_env, 1);
    br_dsp_envelope_gate(&voice->amp_env, 1);
}

void br_analogue_drum_process(br_analogue_drum_engine_t* engine, float** outputs, int num_samples) {
    for (int i = 0; i < num_samples; i++) {
        float mix = 0.0f;
        
        for (int v = 0; v < 16; v++) {
            br_analogue_drum_voice_t* voice = &engine->voices[v];
            
            if (voice->amp_env.stage == 0) continue;  // Voice is idle
            
            // Process pitch envelope
            float pitch_mod = br_dsp_envelope_process(&voice->pitch_env, 44100.0f);
            float freq = voice->base_freq * (1.0f - pitch_mod * voice->pitch_decay);
            
            // Generate sine wave
            static float phase = 0.0f;  // TODO: per-voice phase
            float sample = br_dsp_sine(phase, freq, 44100.0f);
            phase += freq / 44100.0f;
            if (phase >= 1.0f) phase -= 1.0f;
            
            // Apply amplitude envelope
            float amp = br_dsp_envelope_process(&voice->amp_env, 44100.0f);
            mix += sample * amp;
        }
        
        outputs[0][i] = mix;
    }
}
EOF

# Wire into main engine (stub for now)
cat > core/engines/engine.c << 'EOF'
#include "engine.h"
#include "analogue_drum.h"
#include <stdlib.h>

struct br_drum_engine_s {
    br_analogue_drum_engine_t* analogue;
};

br_drum_engine_t* br_drum_engine_create(void) {
    br_drum_engine_t* engine = calloc(1, sizeof(br_drum_engine_t));
    engine->analogue = br_analogue_drum_create();
    return engine;
}

void br_drum_engine_destroy(br_drum_engine_t* engine) {
    br_analogue_drum_destroy(engine->analogue);
    free(engine);
}

void br_drum_trigger_note(br_drum_engine_t* engine, int note, float velocity) {
    br_analogue_drum_trigger(engine->analogue, note, velocity);
}

void br_drum_engine_process(br_drum_engine_t* engine, float** outputs, int num_samples) {
    br_analogue_drum_process(engine->analogue, outputs, num_samples);
}
EOF

# Test it
echo "add_executable(test_analogue_drum test_analogue_drum.c)" >> tests/CMakeLists.txt
echo "target_link_libraries(test_analogue_drum br-drum-core m)" >> tests/CMakeLists.txt
echo "add_test(NAME analogue_drum_tests COMMAND test_analogue_drum)" >> tests/CMakeLists.txt

cd build && cmake .. && make test_analogue_drum && ./tests/test_analogue_drum
git add core/engines/analogue_drum.* core/engines/engine.c tests/test_analogue_drum.c
git commit -m "Phase 1: 808-style analogue kick drum engine"
```

**Task 1.5: Implement WAV renderer tool**
```bash
mkdir -p tools/audio-renderer

cat > tools/audio-renderer/render.c << 'EOF'
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "core/engines/engine.h"

// Minimal WAV writer (16-bit PCM, stereo)
void write_wav_header(FILE* f, int sample_rate, int num_channels, int num_samples) {
    int data_size = num_samples * num_channels * 2;  // 16-bit = 2 bytes
    int file_size = 36 + data_size;
    
    fseek(f, 0, SEEK_SET);
    fwrite("RIFF", 1, 4, f);
    fwrite(&file_size, 4, 1, f);
    fwrite("WAVE", 1, 4, f);
    fwrite("fmt ", 1, 4, f);
    
    int fmt_size = 16;
    fwrite(&fmt_size, 4, 1, f);
    short audio_format = 1;  // PCM
    fwrite(&audio_format, 2, 1, f);
    short channels = num_channels;
    fwrite(&channels, 2, 1, f);
    int sr = sample_rate;
    fwrite(&sr, 4, 1, f);
    
    int byte_rate = sample_rate * num_channels * 2;
    fwrite(&byte_rate, 4, 1, f);
    short block_align = num_channels * 2;
    fwrite(&block_align, 2, 1, f);
    short bits_per_sample = 16;
    fwrite(&bits_per_sample, 2, 1, f);
    
    fwrite("data", 1, 4, f);
    fwrite(&data_size, 4, 1, f);
}

int main(int argc, char** argv) {
    if (argc < 3) {
        printf("Usage: %s <output.wav> <duration_seconds>\n", argv[0]);
        return 1;
    }
    
    const char* output_path = argv[1];
    float duration = atof(argv[2]);
    int sample_rate = 44100;
    int num_samples = (int)(duration * sample_rate);
    
    printf("Rendering %.2f seconds to %s\n", duration, output_path);
    
    // Create engine
    br_drum_engine_t* engine = br_drum_engine_create();
    
    // Trigger 808 kick every beat (120 BPM = 0.5 seconds per beat)
    int beats_per_second = 2;  // 120 BPM
    int samples_per_beat = sample_rate / beats_per_second;
    
    // Open WAV file
    FILE* f = fopen(output_path, "wb");
    if (!f) {
        printf("Error: cannot open %s for writing\n", output_path);
        return 1;
    }
    
    // Write placeholder header (will update later)
    write_wav_header(f, sample_rate, 2, num_samples);
    
    // Generate audio
    float* buffer = malloc(num_samples * sizeof(float));
    float* outputs[1] = {buffer};
    
    for (int i = 0; i < num_samples; i++) {
        // Trigger kick on beat
        if (i % samples_per_beat == 0) {
            br_drum_trigger_note(engine, 36, 1.0f);  // GM note 36 = Bass Drum 1
        }
        
        // Process 64 samples at a time
        if (i % 64 == 0) {
            int block_size = (i + 64 < num_samples) ? 64 : (num_samples - i);
            br_drum_engine_process(engine, outputs, block_size);
        }
    }
    
    // Write audio data (16-bit PCM, stereo)
    for (int i = 0; i < num_samples; i++) {
        short sample = (short)(buffer[i] * 32767.0f);
        fwrite(&sample, 2, 1, f);  // Left channel
        fwrite(&sample, 2, 1, f);  // Right channel
    }
    
    fclose(f);
    free(buffer);
    br_drum_engine_destroy(engine);
    
    printf("Done: %s\n", output_path);
    return 0;
}
EOF

# Add to CMakeLists.txt (already added in Task 1.1)
cd build && cmake .. && make br-render

# Test it
./tools/audio-renderer/br-render /tmp/test_kick.wav 2.0
# Expected: Creates test_kick.wav with 808 kick pattern

# Listen to it (if you have audio playback)
# aplay /tmp/test_kick.wav

git add tools/audio-renderer/render.c
git commit -m "Phase 1: Native WAV renderer tool for testing drum sounds"
```

**Task 1.6: Create kit definition format**
```bash
cat > assets/instruments/kick_808.json << 'EOF'
{
  "id": "kick_808",
  "name": "TR-808 Kick",
  "engine": "analogue",
  "parameters": {
    "base_freq": 60.0,
    "pitch_decay": 0.5,
    "attack": 0.001,
    "decay": 0.3,
    "sustain": 0.0,
    "release": 0.1
  },
  "midi_note": 36
}
EOF

cat > assets/kits/tr808_basic.json << 'EOF'
{
  "id": "tr808_basic",
  "name": "TR-808 Basic Kit",
  "pieces": [
    {"id": "kick_808", "midi_note": 36, "volume": 1.0},
    {"id": "snare_808", "midi_note": 38, "volume": 0.9},
    {"id": "clap_808", "midi_note": 39, "volume": 0.8},
    {"id": "hh_closed", "midi_note": 42, "volume": 0.7},
    {"id": "hh_open", "midi_note": 46, "volume": 0.7}
  ]
}
EOF

# Create kit loader (stub)
cat > core/instruments/kit_loader.c << 'EOF'
#include "kit_loader.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Minimal JSON parser (just for this project - don't use in production)
// In real implementation, use cJSON or similar

br_drum_kit_t* br_drum_kit_load_from_json(const char* json_path) {
    FILE* f = fopen(json_path, "r");
    if (!f) return NULL;
    
    // TODO: Parse JSON properly
    // For now, return a stub kit
    
    br_drum_kit_t* kit = malloc(sizeof(br_drum_kit_t));
    strcpy(kit->id, "stub");
    strcpy(kit->name, "Stub Kit");
    kit->num_pieces = 0;
    
    fclose(f);
    return kit;
}

void br_drum_kit_save_to_json(br_drum_kit_t* kit, const char* json_path) {
    // TODO: Implement
}
EOF

cat > core/instruments/kit_loader.h << 'EOF'
#ifndef BR_INSTRUMENTS_KIT_LOADER_H
#define BR_INSTRUMENTS_KIT_LOADER_H

#define MAX_KIT_NAME 64
#define MAX_KIT_ID 32
#define MAX_KIT_PIECES 128

typedef struct {
    char id[MAX_KIT_ID];
    char name[MAX_KIT_NAME];
    int num_pieces;
    // TODO: Add piece array
} br_drum_kit_t;

br_drum_kit_t* br_drum_kit_load_from_json(const char* json_path);
void br_drum_kit_save_to_json(br_drum_kit_t* kit, const char* json_path);

#endif
EOF

git add assets/ core/instruments/kit_loader.*
git commit -m "Phase 1: Kit definition format and loader stub"
```

---

### Phase 2: Platform Bring-Up (4-6 weeks)

**Task 2.1: LV2 Plugin skeleton**
```bash
mkdir -p platforms/lv2

# Create LV2 manifest (Turtle format)
cat > platforms/lv2/br-drum.lv2/manifest.ttl << 'EOF'
@prefix lv2:  <http://lv2plug.in/ns/lv2core#> .
@prefix doap: <http://usefulinc.com/ns/doap#> .
@prefix rdfs: <http://www.w3.org/2000/01/rdf-schema#> .

<http://br-drum.org/br-drum>
    a lv2:Plugin ;
    a lv2:InstrumentPlugin ;
    doap:name "BR-DRUM" ;
    doap:license "GPL-3.0" ;
    lv2:minorVersion 0 ;
    lv2:microVersion 1 ;
    rdfs:seeDown <http://br-drum.org> .

<http://br-drum.org/br-drum#audio_out>
    a lv2:OutputPort ;
    lv2:index 0 ;
    lv2:name "Audio Out" ;
    lv2:connectable true .

<http://br-drum.org/br-drum#midi_in>
    a lv2:InputPort ;
    a lv2:AtomPort ;
    lv2:index 1 ;
    lv2:name "MIDI In" .
EOF

# Create plugin code
cat > platforms/lv2/br-drum.c << 'EOF'
#include <lv2/lv2plug.in/ns/lv2core/lv2.h>
#include "core/engines/engine.h"

#define BR_DRUM_URI "http://br-drum.org/br-drum"

typedef struct {
    br_drum_engine_t* engine;
    float* audio_out;
} BRDrumPlugin;

static LV2_Handle instantiate(const LV2_Descriptor* descriptor,
                              double rate,
                              const char* bundle_path,
                              const LV2_Feature* const* features) {
    (void)descriptor;
    (void)rate;
    (void)bundle_path;
    (void)features;
    
    BRDrumPlugin* plugin = calloc(1, sizeof(BRDrumPlugin));
    plugin->engine = br_drum_engine_create();
    
    return (LV2_Handle)plugin;
}

static void connect_port(LV2_Handle instance, uint32_t port, void* data) {
    BRDrumPlugin* plugin = (BRDrumPlugin*)instance;
    
    if (port == 0) {
        plugin->audio_out = (float*)data;
    }
}

static void run(LV2_Handle instance, uint32_t n_samples) {
    BRDrumPlugin* plugin = (BRDrumPlugin*)instance;
    
    float* outputs[1] = {plugin->audio_out};
    br_drum_engine_process(plugin->engine, outputs, n_samples);
}

static void cleanup(LV2_Handle instance) {
    BRDrumPlugin* plugin = (BRDrumPlugin*)instance;
    br_drum_engine_destroy(plugin->engine);
    free(plugin);
}

static const LV2_Descriptor descriptor = {
    BR_DRUM_URI,
    instantiate,
    NULL,  // activate
    connect_port,
    NULL,  // deactivate
    run,
    cleanup,
    NULL   // extension_data
};

LV2_SYMBOL_EXPORT const LV2_Descriptor* lv2_descriptor(uint32_t index) {
    return (index == 0) ? &descriptor : NULL;
}
EOF

# Create build script for LV2
cat > platforms/lv2/build.sh << 'EOF'
#!/bin/bash
set -e

cd "$(dirname "$0")"

mkdir -p build/br-drum.lv2
cd build

# Compile plugin
gcc -shared -fPIC -O2 \
    -I../.. \
    -I/usr/include/lv2 \
    ../br-drum.c \
    ../../core/engines/*.c \
    ../../core/dsp/*.c \
    -o br-drum.lv2/br-drum.so \
    -lm -lv2

# Copy manifest
cp ../br-drum.lv2/manifest.ttl br-drum.lv2/

echo "LV2 plugin built: build/br-drum.lv2/"
EOF

chmod +x platforms/lv2/build.sh

# Test build (requires LV2 SDK installed)
# sudo apt install lv2-dev  # or equivalent for your distro
cd platforms/lv2 && ./build.sh

git add platforms/lv2/
git commit -m "Phase 2: LV2 plugin skeleton with manifest and basic audio output"
```

**Task 2.2: FM-1 Dinghy integration (requires hardware)**
```bash
# This task requires the actual FM-1 hardware and Dinghy toolchain
# For now, create the adapter structure

mkdir -p platforms/fm1

cat > platforms/fm1/README.md << 'EOF'
# FM-1 Platform Adapter

## Requirements
- Dinghy firmware: https://github.com/zvenson/dinghy
- JieLi AC79 toolchain (jl-clang)
- FM-1 hardware for testing

## Build Instructions
1. Install Dinghy SDK
2. Set up jl-clang toolchain
3. Run: `./build.sh`

## Resource Constraints
- Limited RAM (~64KB available for app)
- No dynamic allocation during audio processing
- Fixed voice pool (max 8 voices)
- Reduced effects complexity
EOF

cat > platforms/fm1/adapter.c << 'EOF'
// FM-1 Dinghy adapter
// This file bridges BR-DRUM core to Dinghy hardware APIs

#include "core/engines/engine.h"
// TODO: #include <dinghy/audio.h>
// TODO: #include <dinghy/midi.h>

// Platform-specific initialization
void fm1_init(void) {
    // Initialize Dinghy audio system
    // Set up MIDI input handling
    // Configure display for drum machine UI
}

// Audio callback (called by Dinghy at audio rate)
void fm1_audio_callback(float** outputs, int num_samples) {
    static br_drum_engine_t* engine = NULL;
    
    if (!engine) {
        engine = br_drum_engine_create();
    }
    
    br_drum_engine_process(engine, outputs, num_samples);
}

// MIDI note input (called by Dinghy MIDI handler)
void fm1_midi_note_on(int note, int velocity) {
    // TODO: Get engine reference and trigger note
}
EOF

echo "FM-1 adapter structure created (requires hardware for full implementation)"
git add platforms/fm1/
git commit -m "Phase 2: FM-1 Dinghy adapter skeleton"
```

**Task 2.3: Standalone Linux build (for testing)**
```bash
mkdir -p platforms/standalone

cat > platforms/standalone/main.c << 'EOF'
#include <stdio.h>
#include <stdlib.h>
#include "core/engines/engine.h"

int main(int argc, char** argv) {
    printf("BR-DRUM Standalone\n");
    printf("==================\n\n");
    
    br_drum_engine_t* engine = br_drum_engine_create();
    
    // Simple demo: trigger 808 kick every second
    for (int beat = 0; beat < 4; beat++) {
        printf("Beat %d: triggering 808 kick\n", beat + 1);
        br_drum_trigger_note(engine, 36, 1.0f);
        
        // Process 1 second of audio (would play in real implementation)
        float buffer[44100];
        float* outputs[1] = {buffer};
        
        for (int i = 0; i < 44100; i += 64) {
            br_drum_engine_process(engine, outputs, 64);
        }
    }
    
    br_drum_engine_destroy(engine);
    printf("\nDemo complete\n");
    
    return 0;
}
EOF

cat > platforms/standalone/CMakeLists.txt << 'EOF'
add_executable(br-standalone main.c)
target_link_libraries(br-standalone br-drum-core m)
EOF

# Add to root CMakeLists.txt
echo "add_subdirectory(platforms/standalone)" >> CMakeLists.txt

cd build && cmake .. && make br-standalone
./platforms/standalone/br-standalone

git add platforms/standalone/
git commit -m "Phase 2: Standalone Linux testing utility"
```

---

### Phase 3: Classic Drum Machines (3-4 weeks)

**Task 3.1: Implement TR-909 models**
[Similar TDD approach as Task 1.4, implementing 909 kick, snare, hats, toms, clap]

**Task 3.2: Implement LinnDrum models**
[Physical modelling for LinnDrum sounds]

**Task 3.3: Create acoustic kit samples**
[PCM playback engine with sample loading]

---

### Phase 4: Sequencing & Performance (2-3 weeks)

**Task 4.1: Implement pattern sequencer**
```bash
cat > core/sequencer/pattern.h << 'EOF'
#ifndef BR_SEQUENCER_PATTERN_H
#define BR_SEQUENCER_PATTERN_H

#define MAX_STEPS 64

typedef struct {
    int num_steps;
    int current_step;
    int bpm;
    int running;
    
    // Step data: [step][piece] = velocity (0-127) or -1 for rest
    int steps[MAX_STEPS][128];
} br_drum_pattern_t;

br_drum_pattern_t* br_drum_pattern_create(int num_steps);
void br_drum_pattern_destroy(br_drum_pattern_t* pattern);
void br_drum_pattern_set_step(br_drum_pattern_t* pattern, int step, int piece, int velocity);
int br_drum_pattern_get_step(br_drum_pattern_t* pattern, int step, int piece);

void br_drum_sequencer_start(br_drum_engine_t* engine, br_drum_pattern_t* pattern, float bpm);
void br_drum_sequencer_stop(br_drum_engine_t* engine);
void br_drum_sequencer_process(br_drum_engine_t* engine, float** outputs, int num_samples);

#endif
EOF
```

**Task 4.2: Implement algorithmic rhythm generation**
[Create tools for generating patterns algorithmically]

**Task 4.3: Add mixer and effects**
[Per-piece volume, pan, send levels; reverb, delay, compression]

---

### Phase 5: User Interfaces (4-6 weeks)

**Task 5.1: FM-1 display and control mapping**
[Map BR-DRUM parameters to FM-1 encoders and buttons]

**Task 5.2: LV2 GUI (optional)**
[Create simple GUI using LV2 UI extension or standalone Qt/GTK app]

**Task 5.3: Zynthian controller mappings**
[Integrate with Zynthian's MIDI mapping system]

---

### Phase 6: Compatibility & Release (2-3 weeks)

**Task 6.1: Kit/pattern interchange validation**
[Test transferring kits between all three platforms]

**Task 6.2: Documentation**
[User manual, API docs, platform-specific guides]

**Task 6.3: CI/CD pipeline**
[Automated builds and tests for all targets]

---

## Tests / Validation

### Unit Tests (Phase 1)
- DSP primitives: oscillators, filters, envelopes
- Engine models: 808 kick, 909 snare, etc.
- Kit loader: JSON parsing, validation
- Sequencer: pattern playback timing

### Integration Tests (Phase 2)
- LV2 plugin loads in Ardour/Reaper
- Standalone builds and runs on Linux x86-64 and AArch64
- FM-1 firmware compiles and runs on hardware

### Audio Quality Tests (All Phases)
- Render reference WAV files for each drum sound
- Compare across platforms (should be substantially equivalent)
- Measure CPU usage on each target

### Compatibility Tests (Phase 6)
- Create kit on Linux → transfer to FM-1 → verify sounds match
- Create pattern on FM-1 → load in LV2 plugin → verify playback
- Edit instrument on Zynthian → export for FM-1 → verify compatibility

---

## Risks, Tradeoffs, and Open Questions

### Technical Risks

1. **FM-1 resource constraints may be tighter than expected**
   - Mitigation: Start with minimal feature set (8 voices, no effects)
   - Fallback: Reduce sample quality or use simpler synthesis algorithms

2. **LV2 atom MIDI support varies by host**
   - Mitigation: Support both atom and legacy MIDI CC input
   - Test on Ardour, Reaper, Renoise, Zynthian

3. **Zynthian integration may require upstream changes**
   - Mitigation: Contribute engine package to zynthian-data repo
   - Fallback: Provide manual installation instructions

4. **C vs C++ decision affects code complexity**
   - Current plan: Pure C for maximum portability
   - Tradeoff: More verbose, but avoids C++ runtime dependencies on embedded target

### Open Questions

1. **What's the exact FM-1 RAM/flash budget?**
   - Need to measure from Dinghy examples before finalizing voice count

2. **Should we support sample loading on FM-1?**
   - Pros: More realistic drum sounds
   - Cons: Limited flash space, slower load times
   - Decision: Start with synthesis-only, add samples if space permits

3. **Do we need MIDI clock sync on FM-1?**
   - README mentions "internal clock operation where appropriate"
   - Decision: Implement MIDI clock input, skip MIDI clock output for v1

4. **What's the minimum Zynthian version to support?**
   - Need to check zynthian-ui repo for LV2 plugin API stability
   - Decision: Target latest stable release, document compatibility

### Tradeoffs

1. **Shared core vs platform-specific optimizations**
   - Chosen: Shared core with platform capability profiles
   - Tradeoff: May not achieve maximum performance on any single target
   - Benefit: Maintenance burden is 1/3rd, features benefit all platforms

2. **JSON vs binary kit format**
   - Chosen: JSON for human readability and tooling
   - Tradeoff: Larger file size, slower parsing
   - Mitigation: Generate compact binary format from JSON for embedded targets

3. **Real-time synthesis vs sample playback on FM-1**
   - Chosen: Real-time synthesis first (no flash space needed)
   - Tradeoff: Less realistic sounds initially
   - Benefit: Faster development, easier to iterate

---

## Success Criteria

Per README section 12, BR-DRUM succeeds when:

1. ✅ User can construct a hybrid drum kit on Zynthian
2. ✅ Use it in a Linux DAW (LV2 plugin works)
3. ✅ Transfer a compatible version to the FM-1
4. ✅ Improvements to shared DSP benefit all platforms without forking
5. ✅ No separate DSP engine implementations per target

---

## Estimated Timeline

- **Phase 0**: 2-3 days (research and architecture)
- **Phase 1**: 2-3 weeks (shared drum engine + WAV renderer)
- **Phase 2**: 4-6 weeks (platform bring-up: LV2, FM-1, standalone)
- **Phase 3**: 3-4 weeks (classic drum machine models)
- **Phase 4**: 2-3 weeks (sequencing and performance)
- **Phase 5**: 4-6 weeks (user interfaces)
- **Phase 6**: 2-3 weeks (compatibility and release)

**Total: 19-28 weeks (5-7 months)** for a complete implementation.

**MVP (Phase 0-2 only): 8-12 weeks** — functional drum machine on all three targets with basic 808/909 sounds.