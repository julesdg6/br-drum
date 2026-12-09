# BR-DRUM FM-1 Firmware Completion Plan

## Current State Assessment
- **Sound**: Crude oscillator approximations, no real drum character
- **UI**: Most pages render blank or meaningless content  
- **Kit selection**: Display only, no functional logic
- **Build system**: Working (PR #25 merged, emulator updated to v0.2.2-e74ae62)

## Phase 1: Embed Acoustic Drum Samples (Issue #28) ✓ COMPLETE
**Goal**: Make ACOUSTIC kit sound like real drums

### Steps:
1. ✓ Convert WAV files in `assets/samples/acoustic_kit/` to C arrays
   - kick.wav (43KB), snare.wav (26KB), hihat_closed.wav (8.7KB) = 77.5KB total
2. ✓ Create `platforms/fm1/firmware/samples_acoustic.c` with embedded sample data
3. ✓ Implement sample playback engine in audio ISR:
   - Read from const int16_t arrays instead of synthesizing
   - Handle resampling if samples aren't 44.1kHz (all are 44.1kHz, no resampling needed)
   - Apply envelope/velocity scaling
4. ✓ Wire ACOUSTIC kit to use sample playback path
5. ✓ Test build succeeds, PR #30 created

**Memory budget**: 77.5KB samples + ~176KB firmware = fits within constraints ✓

## Phase 2: Improve Synthesis Quality for Other Kits (Issue #28)
**Goal**: Make 808/909/606/SYNTHWV/etc. sound like proper drum machines, not "shitty 4-bit"

### Steps:
1. Redesign voice synthesis with proper sound design:
   - **Kick**: Sine sweep + click transient + low-pass filter for body
   - **Snare**: Band-passed noise + tuned triangle/sine body + short envelope
   - **Hi-hats**: High-passed noise with multiple resonance peaks (metallic character)
   - **Toms**: Sine with pitch drop + resonant filter sweep
   - **Clap**: Multiple band-passed noise bursts with slight timing offsets
2. Add per-kit synthesis parameters:
   - Pitch multipliers/divisors
   - Envelope attack/decay times
   - Filter cutoff/resonance settings
   - Noise mix levels
3. Create kit definition structures mapping each kit to parameter sets
4. Wire kit_select_get_kit() to actually change active parameters
5. Test each kit category sounds distinct and appropriate

## Phase 3: Implement Kit Switching Logic (Issue #29) ✓ COMPLETE
**Goal**: Make kit selection actually do something

### Steps:
1. ✓ Wire UI kit selection to update global `current_kit` variable
2. ✓ Remove `static` from `current_kit` to allow extern access from ui_kit_select.c
3. ✓ Kit selection now affects audio output (ACOUSTIC uses samples, others use synthesis)
4. ✓ PR #32 created and open

**Status**: COMPLETE - kit selection UI now actually changes sound

## Phase 4: Fix UI Display Quality (Issue #27) ✓ IN PROGRESS
**Goal**: Make all pages render meaningful, readable content

### Steps:
1. ✓ PERFORMANCE page: Added kit name display + 16-step indicator with current step highlighted
   - Previously was blank black screen
   - Now shows meaningful information
2. [ ] SEQUENCER page: Grid doesn't show actual trigger states (all C_DIM)
3. [ ] Other pages audit: Verify each renders meaningful content
4. [ ] Test in emulator, capture screenshots to verify fixes

**Status**: IN PROGRESS - PERFORMANCE page fixed, other pages still need work

## Phase 5: Integration Testing & Verification
**Goal**: Verify everything works together before hardware flash

### Steps:
1. Build firmware with all changes
2. Test in emulator:
   - Navigate through all pages
   - Select different kits, verify sound changes
   - Play sequences, verify UI updates correctly
   - Check audio doesn't break up / clip
3. Capture screenshots of each page for documentation
4. Update webapp/emulator with new firmware
5. Only then consider hardware testing (task t4)

## Execution Strategy
- Work sequentially: Phase 1 → 2 → 3 → 4 → 5
- Each phase ends with working, tested code committed via PR
- No more "creating issues and waiting" — actually implementing
- Verify each phase works before moving to next
- Update issues as work progresses

## Memory/Performance Constraints
- Audio ISR must stay under 2900µs per 256-frame block
- No dynamic allocation in audio path
- Samples must fit within RAM/pool budget
- UI redraw latency <100ms
- All fixed-point math (no FPU on AC791N)

## Success Criteria
1. ACOUSTIC kit plays realistic drum samples
2. 808/909/606 kits have distinct, quality synthesized sounds
3. Kit selection audibly changes the sound
4. All UI pages render meaningful content
5. Emulator runs without audio breakage or crashes
6. Ready for hardware testing (pending user approval)
## Phase 2 Progress: Synthesis Improvements ✓ IN PROGRESS
- Added one-pole LPF/HPF filter functions
- Kick: sine sweep + click transient + LPF (8kHz cutoff) for warmth
- Snare: filtered triangle body (12kHz LPF) + reduced noise level
- Hi-hats: HPF (20kHz) for metallic character + resonance mixing
- Per-voice filter state in voice_t struct

Still needed for full #28 resolution:
- Improve tom synthesis (currently simple sine with pitch drop)
- Improve clap/rimshot/cowbell quality
- Consider per-kit parameter variations (808 vs 909 vs 606 characteristics)
