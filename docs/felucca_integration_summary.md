# Felucca Integration - Research Summary & Status Update

**Date**: 2026-12-11  
**Status**: Phase 1 complete, research complete, ready for synthesis fixes

## Executive Summary

We've completed the foundational work needed to improve BR-DRUM:

1. ✅ **Testing Infrastructure Fixed** - Created `tests/run_brdrum_host.sh` that compiles and runs BR-DRUM specifically (not Dinghy's default)
2. ✅ **Root Cause Identified** - BR-DRUM requires transport to be running (`clk_run = true`) before any audio output, even from direct MIDI triggers
3. ✅ **Felucca Research Complete** - Two comprehensive research documents created covering audio patterns and UI conventions
4. ⚠️ **Critical Issue Found** - Kick drum synthesis produces 2377 Hz zero-crossing rate (should be <200 Hz for bass), confirming it sounds like white noise rather than a proper kick

## Key Research Findings from Felucca

### Audio Architecture (from `felucca_audio_patterns.md`)

**Felucca uses HALF_FRAMES = 128** (2.9ms latency) vs Dinghy's 256 (5.8ms). This provides:
- Lower audio latency
- More frequent interrupts (~344 Hz vs ~172 Hz)
- Better responsiveness for live playing

**MIDI Processing Strategy:**
- Felucca does NOT move MIDI to audio ISR (respecting user constraint)
- Instead uses TIMER5 interrupt at 10kHz that nests into audio ISR
- Provides low-latency MIDI input without increasing audio ISR workload
- Voice triggering happens in audio ISR with shared budget management

**Lesson for BR-DRUM:** We can adopt Felucca's HALF_FRAMES=128 configuration to reduce latency from 5.8ms to 2.9ms, but this requires careful testing to ensure CPU budget isn't exceeded.

### UI Patterns (from `felucca_ui_patterns.md`)

**Screen Layout Structure:**
- Header with page title and status indicators
- Four knob cards showing parameter values
- Footer with context-aware button hints
- Consistent navigation flow across pages

**Button Layer System:**
- "Hold a button for its layer, a temporary map of keys and knobs"
- Double-tap to keep layer open, tap again to close
- Context-sensitive buttons show current function in footer

**Encoder Conventions:**
- Absolute mode as default (stepped optional)
- Acceleration: x2 at 20 clicks/sec, x4 at 40 clicks/sec
- KNOB 1-4 assigned consistently across pages

## Current BR-DRUM Issues Discovered

### 1. Transport Dependency Bug
**Problem**: BR-DRUM produces complete silence unless PLAY button is pressed first
**Evidence**: 
- Test script with only MIDI note → 0 non-zero samples (complete silence)
- Test script with `btn 12` (PLAY) + MIDI note → audio detected
**Root Cause**: Line 748 in `brdrum_fm1.c`: `if (clk_run)` gates ALL drum triggering
**Impact**: Direct MIDI playback doesn't work without starting sequencer clock

### 2. Kick Drum Synthesis Quality
**Problem**: Kick drum has 2377 Hz zero-crossing rate (should be ~100-200 Hz)
**Evidence**: 
- Measured ZCR = 2377 Hz on host test output
- Expected for proper 808-style kick: <200 Hz
- Sound quality described as "zx spectrum 8 bit drums" by user
**Root Cause**: Synthesis algorithm likely using wrong frequency parameters or envelope shaping
**Impact**: Kick sounds like white noise/snare hit rather than deep bass thump

### 3. Audio Latency
**Problem**: 98.7ms delay from MIDI trigger to first non-zero sample
**Expected**: <20ms for responsive playing
**Contributing Factors**:
- HALF_FRAMES=256 adds 5.8ms baseline latency
- Main loop polling may add additional delay
- Possible buffering or initialization overhead

## Completed Work

### Files Created/Modified:
1. `tests/run_brdrum_host.sh` - BR-DRUM specific test harness (committed)
2. `docs/research/felucca_audio_patterns.md` - Audio research findings (committed, 341 lines)
3. `docs/research/felucca_ui_patterns.md` - UI research findings (committed, 582 lines)
4. `docs/integration_status_update.md` - This status document

### Test Results:
- ✅ Host test harness compiles and runs successfully
- ✅ Audio output detected when transport is started
- ❌ Kick drum frequency content incorrect (too high)
- ❌ Latency too high (98.7ms vs target <20ms)

## Next Steps (Priority Order)

### Priority 1: Fix Kick Drum Synthesis (CRITICAL)
**Goal**: Make kick drum sound like actual drum, not white noise
**Approach**:
1. Examine `synth_kick_808()` function in `brdrum_fm1.c`
2. Verify frequency sweep parameters (should be 150Hz → 50Hz, not higher)
3. Check envelope shaping (fast attack <5ms, medium decay 100-300ms)
4. Test with host harness after each change
5. Target: ZCR <200 Hz, distinct attack transient, proper decay

**Estimated Time**: 30-60 minutes  
**Risk**: May require fundamental changes to synthesis algorithm

### Priority 2: Fix Transport Dependency Bug
**Goal**: Allow direct MIDI playback without requiring PLAY button press
**Approach**:
1. Modify line 748 in `brdrum_fm1.c` to allow MIDI triggers regardless of `clk_run`
2. Keep sequencer clocking gated by `clk_run` (that's correct behavior)
3. Separate "can trigger sounds" from "sequencer is running"
4. Test both scenarios: MIDI-only and sequencer playback

**Estimated Time**: 15-30 minutes  
**Risk**: Low - straightforward logic change

### Priority 3: Reduce Audio Latency
**Goal**: Get latency below 20ms for responsive playing
**Approach**:
1. Consider adopting Felucca's HALF_FRAMES=128 (reduces baseline from 5.8ms to 2.9ms)
2. Optimize main loop MIDI polling frequency
3. Profile where the 98.7ms delay is coming from
4. May require platform.c changes if framework-level issue

**Estimated Time**: 45-90 minutes  
**Risk**: Medium - buffer size changes affect CPU budget and may cause dropouts

### Priority 4: Apply Felucca UI Patterns
**Goal**: Improve screen designs and button mappings following research findings
**Approach**:
1. Implement consistent header/knob cards/footer layout across all pages
2. Add button layer system (hold for temporary map, double-tap to keep open)
3. Standardize encoder assignments
4. Update user documentation

**Estimated Time**: 2-3 hours  
**Risk**: Low - incremental changes with testing after each page

## Recommendations

1. **Fix synthesis first** - The kick drum sounding wrong is the most critical issue. Without proper drum sounds, all other improvements are moot.

2. **Don't adopt HALF_FRAMES=128 yet** - While Felucca uses 128 for lower latency, we should first fix the synthesis quality issues before optimizing latency. Changing buffer sizes could mask or exacerbate existing problems.

3. **Use emulator for validation** - Since host mode now works (with transport started), use it for rapid iteration on synthesis fixes. Validate final results in fm1-emu before hardware testing.

4. **Create GitHub issues** - For each major fix identified above, create an issue to track progress and document the solution for future reference.

## Research Documents Reference

- **Audio Patterns**: `/home/julesd/Work/BR-Drum/docs/research/felucca_audio_patterns.md` (commit 36a3b71)
- **UI Patterns**: `/home/julesd/Work/BR-Drum/docs/research/felucca_ui_patterns.md` (commit 56c39a1)

Both documents contain detailed code references, architectural comparisons, and actionable recommendations for BR-DRUM improvement.

---

**Next Action**: Begin fixing kick drum synthesis (Priority 1) while keeping research documents as reference material.