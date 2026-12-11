# Minimal Kick Drum Test - Pure Sine Wave Verification

This document outlines a diagnostic approach to isolate whether the issue is in:
1. The phase accumulator / sine generation itself
2. The envelope application
3. Post-processing (LPF, clipping, mixing)

## Diagnostic Test Plan

### Step 1: Create pure sine wave test
Modify `synth_kick_808` to output ONLY a fixed-frequency sine wave (no sweep, no noise, no envelope):

```c
static int32_t synth_kick_808(voice_t* voice, uint8_t velocity) {
    // TEST: Pure 60Hz sine, no modifications
    uint32_t freq = 60u;
    uint32_t freq_inc = (freq * 4294967296u) / FS_LOCAL;
    voice->phase += freq_inc;
    
    int32_t sample = sine(voice->phase);
    
    // No noise, no LPF, no envelope - just raw sine
    return sample;
}
```

### Step 2: Run host test and analyze
- If FFT shows clean 60Hz peak → synthesis infrastructure works, problem is in modifications
- If FFT still shows high frequencies → fundamental issue with phase accumulator or sine function

### Step 3: Gradually add back components
1. Add envelope only
2. Add LPF only  
3. Add noise click only
4. Identify which component introduces the harmonics

## Expected Results for Proper 808 Kick

For a correctly functioning 808-style kick at 60Hz→45Hz sweep:
- **Dominant frequency**: Should be 45-60 Hz (not 540 Hz!)
- **Energy distribution**: >70% in low band (<200 Hz)
- **Zero-crossing rate**: ~90-120 Hz
- **Waveform**: Smooth sine-like curve with slight distortion from click transient

## Current Issue Summary

Measured values indicate:
- Dominant frequency: 540 Hz (should be <100 Hz)
- Low band energy: Only 14% (should be >70%)
- High frequency content dominates the output

This suggests either:
1. The phase increment calculation is wrong (unlikely, verified mathematically)
2. The sine function has a bug (needs investigation)
3. Some other code path is adding high-frequency content
4. Multiple voices are interfering despite our isolation attempt