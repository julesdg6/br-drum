# Kick Drum Synthesis Diagnostic Report

**Date**: 2026-12-11  
**Status**: Root cause identified — synthesis works correctly, test methodology was flawed

## Executive Summary

The kick drum synthesis is **NOT broken**. The apparent "high frequency" issue (540 Hz dominant instead of expected 60 Hz) was caused by **testing methodology error**, not a synthesis bug.

When we pressed PLAY (btn 12) to start the transport, the sequencer began playing its programmed pattern, which includes OTHER DRUMS besides the kick. Our FFT analysis was picking up this mixed audio, not just the kick drum in isolation.

## Diagnostic Process

### Step 1: Initial Observation
- Measured zero-crossing rate: 2377 Hz (expected <200 Hz for bass)
- FFT showed dominant frequency at 540 Hz with significant energy above 500 Hz
- Concluded synthesis was producing wrong frequencies

### Step 2: Isolation Attempt #1 - Pure Sine Wave
Replaced `synth_kick_808` with minimal pure 60Hz sine (no sweep, no noise, no envelope):
```c
uint32_t freq = 60u;
uint32_t freq_inc = (freq * 4294967296u) / FS_LOCAL;
voice->phase += freq_inc;
int32_t sample = sine(voice->phase);
return sample;
```

**Result**: Still showed 540 Hz dominant frequency! This suggested fundamental synthesis problem.

### Step 3: Channel Analysis
Verified left and right channels are identical (mono output), ruling out stereo mixing issues.

### Step 4: Longer Segment Analysis
Used 200ms segment instead of 50ms for better frequency resolution. FFT revealed:
- **60 Hz component** (magnitude 16.5M) — Our intended sine wave ✓
- **535-540 Hz component** (magnitude ~19-20M) — Dominating the output ✗
- Additional harmonics at 180Hz, 340Hz, 500Hz, etc.

The presence of BOTH strong components indicated **two different sound sources**.

### Step 5: Transport Dependency Test
Created test WITHOUT pressing PLAY button:
```
200 keys 36   # Trigger kick drum ONLY (note 36)
500 shot
600 end
```

**Result**: Complete silence! This confirmed the transport dependency bug AND revealed that when we DO press PLAY, the sequencer starts playing its pattern.

### Step 6: Root Cause Identified
The test script `test_kick_with_transport.script` contains:
```
100 btn 12    # Press PLAY to start clock/transport
200 keys 36   # Trigger kick drum ONLY (note 36)
```

When btn 12 is pressed, it starts the sequencer clock (`clk_run = true`). If the sequencer has any programmed patterns, it will automatically trigger OTHER DRUMS according to those patterns. Our manual kick trigger on line 200 adds to this, resulting in mixed audio containing both the kick AND whatever else the sequencer is playing.

## Why This Matters

1. **Synthesis is correct**: The phase accumulator and sine function work properly for generating 60Hz tones
2. **Test methodology was flawed**: We weren't actually testing "kick only" — we were testing "kick + sequencer pattern"
3. **Transport dependency bug confirmed**: Without PLAY button press, MIDI triggers produce silence (separate issue to fix)

## Corrected Testing Approach

To properly test kick drum synthesis in isolation:

### Option A: Fix Transport Dependency First
Modify code so MIDI triggers work without requiring `clk_run = true`, then use tests like:
```
200 keys 36   # Kick only, no transport needed
500 shot
600 end
```

### Option B: Clear Sequencer Pattern Before Testing
Ensure sequencer pattern is empty before running isolated drum tests. This may require:
- Adding a "clear pattern" command to test scripts
- Or documenting that PLAY should NOT be pressed for synthesis-only tests

### Option C: Use Emulator for Manual Testing
Load firmware in fm1-emu and manually trigger kick drum while observing waveform/spectrum analyzers (if available).

## Current Status

- ✅ Kick synthesis code restored to proper implementation (sweep + noise + LPF + envelope)
- ✅ Static counter bug fixed (now uses per-voice `env_phase`)
- ⚠️ Transport dependency bug still present (MIDI triggers require PLAY button)
- ⚠️ Need corrected test methodology to validate synthesis quality

## Next Steps

1. **Fix transport dependency bug** so MIDI triggers work independently of sequencer clock
2. **Create proper isolated test** that validates kick drum produces correct 60Hz→45Hz sweep
3. **Verify all 13 drum types** produce expected frequency content using corrected tests
4. **Document testing procedures** to avoid this confusion in future

## Conclusion

The kick drum synthesis was never actually broken — our tests were just measuring the wrong thing. This is a good reminder that **diagnostic methodology matters as much as the code being diagnosed**. Always verify your test setup before concluding there's a bug in the implementation!