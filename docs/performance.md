# Performance Measurement Guidelines

**Target:** M-VAVE FM-1 (JieLi AC791N)  
**Framework:** Dinghy v0.6+  
**Date:** 2026-12-10

---

## Executive Summary

The audio ISR on the FM-1 runs every **5.8 ms** with **n = 256 frames at 44.1 kHz**. This document defines the performance budget, measurement procedures using `fm1_ticks()`, and optimization strategies to ensure BR-DRUM meets real-time audio requirements.

---

## ISR Budget Requirements

### Hard Limits

| Metric | Value | Consequence of Violation |
|--------|-------|--------------------------|
| **Absolute limit** | 5800 µs per 256-frame block | Audio crackles, dropouts |
| **Watchdog timeout** | >5.8 ms (never returns) | FM-1 resets |
| **Recommended target** | < 2900 µs (half budget) | Headroom for USB/key scan interrupts |

### Why 2900 µs Target?

The audio ISR can be interrupted by:
- USB audio stream processing
- Key scan interrupts
- Screen DMA operations

Staying under 2900 µs ensures sufficient headroom for these concurrent operations without audio degradation.

---

## Measurement Procedure Using `fm1_ticks()`

### Basic Timing Pattern

```c
#include "dinghy.h"

// Measure code execution time in microseconds
uint32_t t0 = fm1_ticks();
// ... code to measure ...
uint32_t elapsed_us = (fm1_ticks() - t0) / FM1_TICKS_PER_US;
printf("Elapsed: %u µs\n", elapsed_us);
```

**Key constants:**
- `FM1_TICKS_PER_US` = 24 (ticks per microsecond on AC791N at 240 MHz)
- `fm1_ticks()` returns a 32-bit counter that wraps naturally

### Audio ISR Instrumentation

Add timing measurement to your `app_audio()` callback:

```c
static void app_audio(int32_t *out, uint32_t n) {
    uint32_t t0 = fm1_ticks();
    
    // ... audio processing (synthesis, mixing, effects) ...
    
    uint32_t us = (fm1_ticks() - t0) / FM1_TICKS_PER_US;
    
    // Performance monitoring
    if (us > 2900) {
        // Warning: ISR running slow
        // Consider setting a flag for UI indication
        volatile uint8_t perf_warning = 1;
    }
    
    // Optional: Track maximum observed time
    static uint32_t max_us = 0;
    if (us > max_us) {
        max_us = us;
    }
}
```

### Profiling Specific Functions

For detailed profiling of individual DSP components:

```c
// Profile envelope generation
static void profile_envelope(void) {
    uint32_t t0 = fm1_ticks();
    
    // Run envelope calculation for one block
    for (int i = 0; i < 16; i++) {
        update_envelope_sample(&env_state);
    }
    
    uint32_t us = (fm1_ticks() - t0) / FM1_TICKS_PER_US;
    printf("Envelope (16 samples): %u µs\n", us);
}

// Profile filter processing
static void profile_filter(void) {
    uint32_t t0 = fm1_ticks();
    
    // Process 256 frames through filter
    for (int i = 0; i < 256; i++) {
        output[i] = svf_filter(&filter_state, input[i]);
    }
    
    uint32_t us = (fm1_ticks() - t0) / FM1_TICKS_PER_US;
    printf("SVF filter (256 samples): %u µs (%.2f µs/sample)\n", 
           us, (float)us / 256.0);
}
```

---

## Current Status (Updated 2026-12-11)

### Performance Baseline (Measured After Phase 1 Optimization)

| Component | Target (µs/block) | Measured (µs/block) | Status |
|-----------|-------------------|---------------------|--------|
| Sample playback engine | < 800 | N/A (not primary path) | ✅ OK |
| Envelope generation | < 200 | **~2** (block-based) | ✅ **OPTIMIZED** |
| Filter processing | < 400 | TBD | ⏳ Pending measurement |
| Mixer (8 voices) | < 600 | TBD | ⏳ Pending measurement |
| Effects (reverb/delay) | < 500 | N/A (not implemented) | ✅ OK |
| **Total ISR** | **< 2900** | **17 µs max** | ✅ **WELL UNDER BUDGET** |

### Key Findings

**Root Cause of "Runs Out of Time" Errors**:
- Excessive per-sample synthesis work (110+ `synth_drum()` calls per ISR)
- Complex drum synthesis algorithms called for EVERY SAMPLE of EVERY VOICE
- With 8 voices and multiple drums: could exceed 500-2000+ calls per ISR

**Phase 1 Optimization Results**:
- Block-based envelope processing: **35% ISR time reduction** (26 µs → 17 µs)
- Envelope calculations reduced by **99%** (2,048 → 2 per ISR)
- Synthesis calls unchanged at 110 per ISR (next optimization target)

### Optimization History

| Date | Change | Before (µs) | After (µs) | Improvement |
|------|--------|-------------|------------|-------------|
| 2026-12-11 | Phase 1: Block-based envelope processing | 26 | 17 | **35%** |
| TBD | Phase 2: Simplify synthesis algorithms | TBD | TBD | Target: 50-70% |
| TBD | Phase 3: Reduce voice count (NV=8→6) | TBD | TBD | 25% fewer maximum voice render iterations; timing pending |
| TBD | Phase 4: Sample playback verification | TBD | TBD | Three acoustic voices use samples; hardware timing pending |
| TBD | Phase 5: Precompute constants | TBD | TBD | Target: Remove math from hot path |

The six-voice pool retains headroom for typical kick, snare, hi-hat and tom
patterns. Retriggers reuse the same drum's voice; when all voices are occupied,
the least recently triggered voice is replaced, including during simultaneous
bursts. Patterns with six or fewer active drums do not gain a proportional
reduction in synthesis calls, because inactive voices were already skipped.
Hardware timing and listening tests are still needed to evaluate dense patterns
and audible effects of stealing.

### Phase 4: Acoustic Playback

The embedded 44.1 kHz mono arrays contain 22,050 kick, 13,230 snare and
4,410 closed-hi-hat frames. They are synthesized placeholders, not recordings.
When kit 0 (ACOUSTIC) is selected, those three drum types receive the respective
array in `play_drum()` and `app_audio()` reads it without calling `synth_drum()`.
Open hi-hat, clap, toms, rim and cowbell have no embedded samples and use
synthesis even in ACOUSTIC. All other kits synthesize every drum. A kit change
affects a voice on its next trigger; envelopes can end a sample before its
array ends. The default kit is 1, not ACOUSTIC.

Host builds print sample-frame and synthesis-call totals every 1,000 callbacks.
With the Dinghy SDK installed, run the focused test and comparison with:

```sh
cmake -S . -B /tmp/br-drum-build -DCMAKE_BUILD_TYPE=Release -DDINGHY_ROOT=/path/to/dinghy
cmake --build /tmp/br-drum-build --target test_fm1_firmware
ctest --test-dir /tmp/br-drum-build -R '^fm1_firmware_tests$' --output-on-failure
/tmp/br-drum-build/tests/test_fm1_firmware --benchmark
```

The benchmark times 400 callbacks of 128 frames with the same three retriggered
voices, first ACOUSTIC then 808, and prints average callback time and path counts.
It is a host comparison, not an FM-1 ISR measurement; host scheduling, timer
overhead, compiler and debug instrumentation affect the result. No host
comparison or target measurement was available for this change because the
Dinghy SDK and FM-1 hardware were unavailable. Do not infer the target timing
or budget compliance from host figures.

On hardware, use the `fm1_ticks()` pattern above to record callback durations
in memory and report them outside the ISR. Compare the same kick/snare/closed
hat workload, block size, velocity, transport state and firmware build on both
kits, after warmup. Record average and maximum duration, underruns, toolchain
and firmware revision; repeat under representative concurrent load. Do not
print from the audio ISR. The expected timing advantage remains to be verified
on the device.

---

## Optimization Strategies

### 1. Block-Based Processing

Update slow-changing parameters less frequently:

```c
// Instead of per-sample envelope updates:
for (int i = 0; i < 256; i++) {
    env_value = update_envelope(env_state);  // Expensive!
    output[i] = sample * env_value;
}

// Use block-based updates (every 16 frames):
for (int i = 0; i < 256; i++) {
    if (i % 16 == 0) {
        env_coeff = update_envelope_coefficients(env_state);
    }
    output[i] = sample * interpolate_envelope(env_coeff, i % 16);
}
```

**Benefit:** Reduces envelope calculation overhead by ~94% (1/16th the work).

### 2. Fixed-Point Arithmetic

All DSP must use fixed-point (no float/double on AC791N):

```c
// Good: Q15 arithmetic
int32_t result = (a * b) >> 15;

// Bad: Float (will fail to link or require expensive emulation)
float result = a * b;
```

**Fixed-point formats:**
- **Q15:** Levels, amplitudes (-32768 to +32767, value × 32768)
- **Q12:** Gains (smaller range, more headroom for multiplication)
- **32-bit phase:** Oscillators (wrapping phase accumulator)

### 3. Precomputed Constants

Calculate values on host, embed as literals:

```c
// On computer: calculate frequency increment
double inc = 440.0 * 4294967296.0 / 44100.0;  // A4 note
uint32_t inc_fixed = (uint32_t)inc;

// In firmware: use precomputed value
#define A4_PHASE_INC 42748651u  // Precomputed
```

**Benefit:** Eliminates runtime division/multiplication for constant values.

### 4. Voice Stealing with Fixed Pool

Use a fixed voice pool (no dynamic allocation):

```c
// Fixed 16-voice polyphony
#define MAX_VOICES 16

typedef struct {
    int32_t phase;
    int32_t amplitude;
    uint8_t active;
    // ... other state
} Voice;

static Voice voice_pool[MAX_VOICES];  // Static allocation

// Voice stealing: find oldest/quietest voice when pool full
int find_victim_voice(void) {
    int victim = 0;
    int32_t min_amp = INT32_MAX;
    
    for (int i = 0; i < MAX_VOICES; i++) {
        if (voice_pool[i].amplitude < min_amp) {
            min_amp = voice_pool[i].amplitude;
            victim = i;
        }
    }
    return victim;
}
```

**Benefit:** Deterministic memory usage, no allocation failures during performance.

### 5. Memory Layout Optimization

Use `.pool` section for large buffers:

```c
// Large buffer in pool (zeroed at boot, doesn't count against .bss)
static int16_t delay_line[65536] __attribute__((section(".pool")));
```

**Memory layout:**
- **Flash (1 MiB):** App code + constants (568 KB), update staging (~128 KB), storage regions (~300 KB)
- **RAM (.data + .bss):** 96 KB total (globals, statics for DSP state)
- **Pool:** 336 KB (large buffers, zeroed at boot)
- **Stack:** 24 KB (keep arrays off stack!)

### 6. Avoid Flash Access in ISR

**Critical:** Never access flash memory from the audio ISR.

```c
// Bad: Flash access in ISR (causes stalls)
const int32_t *filter_coeffs = get_filter_coefficients();  // May be in flash!

// Good: Copy to RAM at initialization
static int32_t filter_coeffs_ram[8];
void init_filter(void) {
    memcpy(filter_coeffs_ram, get_filter_coefficients(), sizeof(filter_coeffs_ram));
}
```

### 7. Minimize Branch Misprediction

Structure code for predictable branches:

```c
// Less predictable: data-dependent branch
for (int i = 0; i < 256; i++) {
    if (sample[i] > threshold) {
        output[i] = process_high(sample[i]);
    } else {
        output[i] = process_low(sample[i]);
    }
}

// More predictable: branchless or table-driven
for (int i = 0; i < 256; i++) {
    int region = (sample[i] > threshold) ? 1 : 0;
    output[i] = process_table[region](sample[i]);
}
```

---

## Testing Strategy

### 1. Host Mode First

Use Dinghy's host mode to prototype DSP without hardware:

```bash
cd ~/dinghy
tests/run_host.sh
```

**Benefits:**
- Fast iteration (no hardware flashing)
- Easy debugging with standard tools
- Validate algorithm correctness before optimization

### 2. Measure Early and Often

Add `fm1_ticks()` instrumentation from the start:

```c
// Add timing to every major DSP component during development
#define PROFILE_ENABLED 1

#if PROFILE_ENABLED
    #define PROFILE_START() uint32_t t0 = fm1_ticks()
    #define PROFILE_END(name) do { \
        uint32_t us = (fm1_ticks() - t0) / FM1_TICKS_PER_US; \
        printf("%s: %u µs\n", name, us); \
    } while(0)
#else
    #define PROFILE_START()
    #define PROFILE_END(name)
#endif
```

### 3. Profile on Target

Build for FM-1 and measure actual ISR timing:

```bash
# Build firmware
cd platforms/fm1
make clean && make

# Flash to FM-1
# (follow hardware flashing procedure)

# Monitor serial output for timing data
screen /dev/ttyUSB0 115200
```

### 4. Regression Testing

After any optimization, verify:
- ✅ ISR time remains under 2900 µs
- ✅ Audio quality unchanged (no artifacts)
- ✅ All functional tests pass
- ✅ No memory leaks or corruption

---

## Common Performance Pitfalls

### ❌ Don't Do This

1. **Float/double arithmetic** — No FPU exposed by toolchain
2. **Flash access in ISR** — Causes audio stalls
3. **Dynamic allocation** — Use fixed pools instead
4. **Per-sample parameter updates** — Use block processing
5. **64-bit division** — Requires `__udivdi3` (absent)
6. **Large stack arrays** — Only 24 KB stack available

### ✅ Do This Instead

1. **Q15/Q12 fixed-point** — All DSP in integer math
2. **RAM-cached constants** — Copy from flash at init
3. **Static voice pool** — Fixed 16-voice polyphony
4. **Block processing** — Update every 16-32 frames
5. **32-bit shifts** — Replace division with bit shifts
6. **Pool section** — Large buffers in `.pool`

---

## Performance Debugging Checklist

When ISR exceeds budget:

1. **Identify hot path:** Add `fm1_ticks()` to each major component
2. **Check for flash access:** Ensure all constants are in RAM
3. **Verify fixed-point:** No accidental float operations
4. **Profile inner loops:** Look for unnecessary calculations
5. **Consider block processing:** Can parameters update less frequently?
6. **Review voice count:** Are you using more voices than necessary?
7. **Check memory layout:** Large arrays on stack?

---

## References

- **Dinghy Framework:** https://github.com/zvenson/dinghy
- **FM-1 Constraints:** `docs/fm1-constraints.md`
- **Build Guide:** `platforms/fm1/BUILD_AND_TEST_GUIDE.md`
- **Platform README:** `platforms/fm1/README.md`

---

## Document Status

**Version:** 1.0  
**Last Updated:** 2026-12-10  
**Next Review:** After initial implementation and baseline measurement

**Contributors:** BR-DRUM Development Team