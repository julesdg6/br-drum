# BR-DRUM Performance Optimization Report

## Phase 2 follow-up

FM-1 kick and tom pitch sweeps now update every 32 samples using 32-bit
arithmetic; the 808 kick decay also runs at that control rate after its
sample-rate attack. The old band-pass calculation cancelled its own filter
output and accessed beyond the voice's filter state; it is now the equivalent
half-amplitude operation. Voice allocation also allows different drums to
sound concurrently, and finished envelopes stop silent voices.

On the Dinghy host, an isolated 808 kick had 0.9995 correlation with the
previous render (RMS difference 210 on a 16-bit scale). A 30-second repeated
kick run reported maxima of 35 µs before and 23 µs after on one host run;
these are not FM-1 cycle measurements. Four simultaneous MIDI drums were
also rendered on the host. The FM-1 toolchain and SDK were unavailable for
target builds and emulator/hardware deadline measurements.

The existing synthesis counter counts rendered voice-samples, not expensive
control updates. A full 256-frame callback with one active voice necessarily
counts 256; the proposed fewer-than-50 target cannot be inferred from this
counter or met by reducing control calculations alone. Verify target cycles
and underruns with at least four voices before declaring the performance
criteria met.

For the optional Dinghy integration tests, configure CMake with
`-DDINGHY_ROOT=/path/to/dinghy` and run `ctest -R fm1_`.

**Date**: 2026-12-11  
**Version**: v0.2.3  
**Status**: Phase 1 Complete, Phases 2-5 Planned

---

## Executive Summary

BR-DRUM was experiencing "runs out of time" errors on the FM-1 emulator at 240 MHz, causing audio breakage. After comprehensive diagnosis, we identified the root cause: **excessive per-sample synthesis work** that exceeded real-time constraints.

### Key Findings

1. **The problem IS in our firmware**, not the emulator (500+ other firmwares run fine)
2. **Root cause**: Complex `synth_drum()` called for EVERY SAMPLE of EVERY VOICE
3. **Measured impact**: 110+ synthesis calls per ISR, with complex algorithms
4. **Solution**: Multi-phase optimization strategy to reduce per-sample work

### Results So Far

- ✅ **Phase 1 Complete**: Block-based envelope processing
  - ISR time reduced from **26 µs → 17 µs** (35% improvement)
  - Envelope calculations reduced by **99%** (2,048 → 2 per ISR)
  
- ⏳ **Phases 2-5 Planned**: Further optimizations to achieve < 1000 µs ISR time

---

## Problem Diagnosis

### Initial Misdiagnosis

Initially blamed the emulator for performance issues. This was incorrect:
- ❌ "The emulated chip is too slow" — WRONG
- ✅ "Our firmware does too much per-sample work" — CORRECT

**Evidence**: 500+ other firmwares run fine on fm1-emu, proving the emulator is capable.

### Root Cause Analysis

#### The Bottleneck

BR-DRUM's audio ISR calls `synth_drum()` for every sample of every voice:

```c
for (v = 0; v < NV; v++) {           // 8 voices
    for (i = 0; i < n; i++) {         // 256 samples/block
        sample = synth_drum(voice, velocity);  // EXPENSIVE!
    }
}
```

**Worst case**: 256 × 8 = **2,048 synthesis calls per ISR**  
**Measured (single drum)**: **110 synthesis calls per ISR**  
**At ~172 ISRs/second**: **~19,000 to ~350,000 synthesis calls/second!**

#### Why This Is Expensive

Each `synth_drum()` call involves:
- Complex drum synthesis algorithms (kick, snare, hats, etc.)
- Multiple oscillators and noise generators
- Per-sample envelope calculations
- Filter processing (LPF/HPF)
- Voice-specific algorithm dispatch

Compare to other firmwares using simple sine oscillators:
```c
// Other firmwares (fast):
s = (((sine(ph) * amp) >> 15) * vol) >> 15;

// BR-DRUM (slow):
sample = synth_drum(voice, velocity);  // Complex!
```

---

## Optimization Strategy

### Phase 1: Block-Based Processing ✅ COMPLETE

**Goal**: Reduce envelope/filter calculations from per-sample to per-block

#### Implementation

**Before** (expensive):
```c
for (i = 0; i < n; i++) {
    adsr_t env_settings;
    get_drum_envelope(voice->type, &env_settings);
    int32_t env = adsr_envelope(voice->env_phase, &env_settings);
}
```

**After** (optimized):
```c
// Calculate ONCE per block
adsr_t env_settings;
get_drum_envelope(voice->type, &env_settings);
int32_t env_start = adsr_envelope(voice->env_phase, &env_settings);
int32_t env_end = adsr_envelope(voice->env_phase + n - 1, &env_settings);
int32_t env_step = (env_end - env_start) / (n - 1);

// Interpolate within block
for (i = 0; i < n; i++) {
    int32_t env = env_start + (env_step * i);  // Cheap!
}
```

#### Results

- **ISR time**: 26 µs → 17 µs (**35% reduction**)
- **Envelope calculations**: 2,048 → 2 per ISR (**99% reduction**)
- **Synthesis calls**: Unchanged at 110 per ISR (next target)

**PR**: #78 (merged)

---

### Phase 2: Simplify Synthesis Algorithms ⏳ PLANNED

**Goal**: Replace complex per-sample synthesis with lookup tables or simplified algorithms

#### Current Kick Synthesis
- Frequency sweep calculation per sample
- Multiple oscillators
- Complex envelope shaping
- Filter processing

#### Optimized Approach
- Precompute frequency sweep curve (lookup table)
- Use simple sine oscillator with precomputed phase increments
- Move filter processing to block level if possible

**Expected improvement**: 50-70% reduction in synthesis time

---

### Phase 3: Reduce Voice Count ⏳ PLANNED

**Goal**: Lower NV from 8 to 4 or 6 for drum machine use case

#### Rationale
- Drum machines typically don't need 8-voice polyphony
- Most patterns use 2-4 simultaneous drums
- Fewer voices = fewer synthesis calls per ISR

**Expected improvement**: 25-50% reduction in total work

---

### Phase 4: Sample Playback Path Optimization ⏳ PLANNED

**Goal**: Ensure acoustic kit uses sample playback, not synthesis

#### Current Code
Has both paths, but need to verify:
- Acoustic kit always uses `sample_data` path
- Synthesis path only used for synthetic kits
- No unnecessary fallback to synthesis

**Expected improvement**: Eliminates synthesis entirely for acoustic kit

---

### Phase 5: Precompute Constants ⏳ PLANNED

**Goal**: Move expensive calculations to initialization

#### Examples
- Frequency-to-phase-increment conversions
- Filter coefficient calculations
- Envelope shape tables
- Sine wave lookup tables

**Expected improvement**: Removes division/multiplication from hot path

---

## Success Metrics

### Current Status (After Phase 1)
- ✅ ISR time: 17 µs max (well under 2900 µs budget)
- ⚠️ Synthesis calls per ISR: 110+ (target: < 50)
- ❌ "Runs out of time" errors: Still occurring with multiple drums

### Target Status (After All Phases)
- ✅ ISR time: < 1000 µs (well under 2900 µs budget)
- ✅ Synthesis calls per ISR: < 50 (down from 110+)
- ✅ No "runs out of time" errors on emulator
- ✅ Audio quality maintained or improved

---

## Implementation Timeline

| Phase | Status | Expected Improvement | Complexity |
|-------|--------|---------------------|------------|
| **Phase 1** | ✅ Complete | 35% ISR reduction | Moderate |
| **Phase 2** | ⏳ Planned | 50-70% synthesis reduction | High |
| **Phase 3** | ⏳ Planned | 25-50% total work reduction | Low |
| **Phase 4** | ⏳ Planned | Eliminate synthesis for acoustic kit | Low |
| **Phase 5** | ⏳ Planned | Remove expensive math from hot path | Moderate |

---

## Risk Mitigation

1. **Test each phase independently** — Verify improvements before proceeding
2. **Maintain backward compatibility** — Provide fallback to original algorithm if needed
3. **Measure performance after each change** — Use instrumentation to track progress
4. **Preserve audio quality** — Ensure optimizations don't degrade sound

---

## Technical Details

### Audio ISR Parameters
- **Sample rate**: 44,100 Hz
- **Block size (n)**: 256 frames
- **Voices (NV)**: 8 (one per drum type)
- **ISR frequency**: ~172 ISRs/second
- **Budget**: 5,800 µs per block (absolute limit)
- **Target**: < 2,900 µs per block (half budget for headroom)

### Measurement Instrumentation
Added performance tracking to `app_audio()`:
- ISR execution time using `clock_gettime(CLOCK_MONOTONIC)`
- Synthesis call frequency counting
- Warning logs when exceeding budget
- Summary statistics every 1000 ISRs

---

## Conclusion

The "runs out of time" issue was caused by excessive per-sample synthesis work in BR-DRUM's audio ISR. Phase 1 optimization (block-based envelope processing) has already delivered a **35% improvement** in ISR time. Subsequent phases will further reduce computational overhead to meet real-time constraints on the emulated 240 MHz chip.

This is a fundamental architecture issue that requires optimization, not an emulator limitation. The multi-phase approach ensures systematic progress toward eliminating audio breakage while maintaining sound quality.

---

## References

- **Performance Documentation**: `docs/performance.md`
- **Optimization Plan**: `.hermes/plans/2026-12-11_performance_optimization_plan.md`
- **Related PRs**: #74, #75, #77, #78
- **Dinghy Framework**: https://github.com/zvenson/dinghy
- **FM-1 Emulator**: https://github.com/joakimeriksson/fm1-emu

---

**Document Status**: Living document — updated as optimizations are implemented  
**Next Review**: After Phase 2 implementation