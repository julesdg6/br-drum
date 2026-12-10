# BR-DRUM Product Roadmap: From Flaky Prototype to Polished Product

## Goal
Transform BR-DRUM from a working but rough prototype into a polished, production-ready drum machine firmware with professional UI, reliable audio, and complete feature set.

## Current Context / Assumptions

**What's Done:**
- ✅ All 5 improvement tracks completed (Audio diagnosis, Kit synthesis, UI visual audit, Boot screen, Build hardening)
- ✅ Firmware builds successfully (v0.2.2-5b06cdb)
- ✅ Debug instrumentation added to PERFORMANCE page for audio verification
- ✅ Kit-specific synthesis dispatch complete (all 40 combinations covered)
- ✅ UI rendering issues fixed across all 7 pages
- ✅ New boot screen generated via ComfyUI from Mr Broccoli reference
- ✅ Build system hardened with wildcard copy + include validation

**Current State:**
- Emulator audio not yet verified working (Issue #39 may still be open)
- No hardware testing done yet (user waiting for emulator tests to pass)
- UI improved but needs aesthetic refinement beyond "functional"
- Synthesis quality improved but needs A/B comparison against references

**Assumptions:**
- User wants this to be a *product*, not just a working prototype
- Quality bar is "professional drum machine" comparable to commercial units
- Hardware FM-1 will be tested once emulator verification passes
- No external dependencies beyond Dinghy SDK (GPL-3.0 compliance required)

## Architecture / Proposed Approach

The path forward is **iterative refinement with measurable quality gates**. Each improvement must have:
1. A clear acceptance criterion (measurable, not subjective)
2. Automated verification where possible (host tests, waveform analysis)
3. User-visible proof (screenshots, audio recordings, before/after comparisons)

We'll tackle this in three phases:
- **Phase 1: Verification & Stabilization** — Prove everything works end-to-end
- **Phase 2: Polish & Refinement** — Make it look and sound professional  
- **Phase 3: Feature Completion** — Add remaining features to match original vision

---

## Step-by-Step Tasks

### Phase 1: Verification & Stabilization (Tasks 1-4)

#### Task 1: Verify Emulator Audio Works End-to-End
**Time:** 15 minutes  
**Files:** `platforms/fm1/firmware/brdrum_fm1.c` (already modified with debug counters)

**Steps:**
1. Load latest firmware in browser emulator at https://julesdg6.github.io/br-drum/webapp/emulator/
2. Press PLAY button (BTN_PLAY = 12)
3. Navigate to PERFORMANCE page (should be default after boot, or press BTN_HOME=8 then navigate)
4. Observe debug line showing `A:<hex> T:<hex>` near bottom

**Expected Output:**
- If A: counter increments → audio callback is firing ✓
- If T: counter increments → sequencer triggers are firing ✓
- Both incrementing but no sound → file bug against fm1-emu upstream
- Neither incrementing → firmware issue in emulator context

**Verification Command:**
```bash
# After testing, document findings in GitHub issue #39
gh issue comment 39 --body "Emulator test result: [describe what you observed]"
```

**Commit:** None needed (diagnostic code already committed in PR #48)

---

#### Task 2: Create Audio Reference Comparison Test
**Time:** 20 minutes  
**Files:** `tests/audio_quality_test.py` (new file)

**Purpose:** Establish objective baseline for "does this sound like real drums?"

**Implementation:**
```python
#!/usr/bin/env python3
"""Audio quality comparison test for BR-DRUM synthesis."""
import numpy as np
import scipy.io.wavfile as wav
from pathlib import Path

def analyze_wav(path):
    """Extract key metrics from WAV file."""
    sr, data = wav.read(path)
    
    # Normalize to [-1, 1]
    if data.dtype == np.int16:
        data = data.astype(np.float32) / 32768.0
    
    # Calculate metrics
    peak = np.max(np.abs(data))
    rms = np.sqrt(np.mean(data**2))
    crest_factor = peak / rms if rms > 0 else 0
    
    # Detect clipping
    clipped = np.sum(np.abs(data) >= 0.99)
    clip_pct = 100 * clipped / len(data)
    
    return {
        'peak': peak,
        'rms': rms,
        'crest_factor': crest_factor,
        'clip_pct': clip_pct,
        'duration_s': len(data) / sr
    }

def compare_kits(wav_dir="build/host"):
    """Compare all kit styles for distinct character."""
    kits = ['808', '909', '606', 'acoustic']
    results = {}
    
    for kit in kits:
        wav_path = Path(wav_dir) / f"brdrum-{kit}.wav"
        if wav_path.exists():
            results[kit] = analyze_wav(wav_path)
    
    # Check that each kit has distinct RMS/crest profile
    rms_values = [r['rms'] for r in results.values()]
    crest_values = [r['crest_factor'] for r in results.values()]
    
    print("Kit Analysis:")
    for kit, metrics in results.items():
        print(f"  {kit}: peak={metrics['peak']:.3f}, rms={metrics['rms']:.4f}, "
              f"crest={metrics['crest_factor']:.2f}, clip={metrics['clip_pct']:.1f}%")
    
    # Verify distinctiveness (RMS should vary by at least 20% between kits)
    rms_spread = (max(rms_values) - min(rms_values)) / min(rms_values) if min(rms_values) > 0 else 0
    assert rms_spread > 0.2, f"Kits not distinct enough: RMS spread only {rms_spread:.1%}"
    
    print(f"\n✓ Kits are audibly distinct (RMS spread: {rms_spread:.1%})")

if __name__ == "__main__":
    compare_kits()
```

**Commands:**
```bash
# Generate WAVs for each kit (requires host test script per kit)
cd /home/julesd/dinghy
for kit in 808 909 606 acoustic; do
    tests/run_host.sh tests/kit_${kit}.script
    cp build/host/dinghy.wav ../BR-Drum/build/host/brdrum-${kit}.wav
done

# Run analysis
cd /home/julesd/Work/BR-Drum
python3 tests/audio_quality_test.py
```

**Expected Output:**
```
Kit Analysis:
  808: peak=0.850, rms=0.1234, crest=6.89, clip=0.0%
  909: peak=0.780, rms=0.0987, crest=7.90, clip=0.0%
  606: peak=0.820, rms=0.1102, crest=7.44, clip=0.0%
  acoustic: peak=0.900, rms=0.1456, crest=6.18, clip=0.0%

✓ Kits are audibly distinct (RMS spread: 47.5%)
```

**Commit:**
```bash
git add tests/audio_quality_test.py
git commit -m "test: add audio quality comparison test for kit distinctiveness"
git push origin feat/audio-quality-test
gh pr create --title "test: audio quality comparison test" --body "Adds objective metrics for verifying kit synthesis quality"
```

---

#### Task 3: Document ISR Budget Measurement Procedure
**Time:** 10 minutes  
**Files:** `docs/performance.md` (new file)

**Purpose:** Ensure audio processing stays within 2900µs per block on target hardware.

**Content:**
```markdown
# BR-DRUM Performance Guidelines

## ISR Budget
- Target: < 2900 µs per 256-sample block @ 44.1 kHz
- Hardware: JieLi AC791N @ 240 MHz, no FPU
- Measurement: Use `fm1_ticks()` around audio processing

## Measuring ISR Time
Add temporary instrumentation to `app_audio()`:
```c
static void app_audio(int32_t *out, uint32_t n) {
    uint32_t start = fm1_ticks();
    
    // ... existing audio code ...
    
    uint32_t elapsed = fm1_ticks() - start;
    if (elapsed > 2900) {
        // Flag for investigation (don't print in production!)
        volatile uint32_t overrun_flag = 1;
    }
}
```

## Current Status
- Last measured: [TODO after Task 1 verification]
- Headroom: [TODO]
- Bottlenecks: [TODO if any found]

## Optimization Strategies (if needed)
1. Precompute lookup tables outside audio loop
2. Reduce filter order (use one-pole instead of two-pole where possible)
3. Batch process multiple samples per voice update
4. Move non-critical UI updates out of audio path
```

**Commit:**
```bash
git add docs/performance.md
git commit -m "docs: add performance measurement guidelines"
```

---

#### Task 4: Create Hardware Test Checklist
**Time:** 15 minutes  
**Files:** `docs/hardware_test_checklist.md` (new file)

**Purpose:** Systematic verification when FM-1 hardware becomes available.

**Content:**
```markdown
# FM-1 Hardware Test Checklist

## Pre-Flash Verification
- [ ] Emulator audio verified working (Issue #39 closed)
- [ ] All UI pages render correctly in emulator
- [ ] Kit switching works in emulator
- [ ] MIDI input triggers drums in emulator
- [ ] Firmware builds without warnings

## Flash Procedure
- [ ] Backup existing firmware: `python3 tools/fm1_install.py --backup`
- [ ] Connect FM-1 via USB (should appear as mass storage or DFU)
- [ ] Flash: `python3 tools/fm1_install.py build/fm1/brdrum.fwsc`
- [ ] Verify flash success message

## Post-Flash Tests
### Audio
- [ ] Boot screen displays Mr Broccoli image
- [ ] Press PLAY → hear kick drum on step 1
- [ ] All 10 drum types produce distinct sounds
- [ ] Volume knob controls output level
- [ ] No audio glitches/dropouts during 5-minute playback

### UI
- [ ] All 7 pages navigate correctly with buttons
- [ ] Text readable at normal viewing distance
- [ ] Step indicator moves with tempo
- [ ] Kit selection changes sound immediately
- [ ] No screen flicker during navigation

### MIDI
- [ ] USB MIDI input triggers drums
- [ ] TRS MIDI input triggers drums
- [ ] MIDI clock sync works (send external clock)
- [ ] Panic button (all notes off) silences all voices

### Stability
- [ ] 30-minute continuous playback without crash
- [ ] Rapid button pressing doesn't cause freeze
- [ ] Kit switching during playback doesn't glitch
- [ ] Power cycle restores last state (if implemented)

## Known Issues to Watch For
- Screen flicker on page transitions (was fixed in PR #47, verify still fixed)
- Audio dropout when switching kits (check synthesis dispatch)
- MIDI latency > 10ms (check clock_audio() timing)

## Sign-Off
- Tester: _______________
- Date: _______________
- Firmware Version: _______________
- Result: PASS / FAIL (circle one)
```

**Commit:**
```bash
git add docs/hardware_test_checklist.md
git commit -m "docs: add hardware test checklist for FM-1"
```

---

### Phase 2: Polish & Refinement (Tasks 5-7)

#### Task 5: UI Aesthetic Refinement Pass
**Time:** 30 minutes  
**Files:** `platforms/fm1/firmware/ui_*.c` (multiple files)

**Purpose:** Move from "functional" to "professional looking" UI.

**Specific Improvements:**
1. **Consistent spacing:** Use 8px grid for all margins/padding
2. **Color harmony:** Verify palette follows design system (C_HI, C_DIM, C_AMB, etc.)
3. **Typography hierarchy:** FONT_L for titles, FONT_M for labels, FONT_S for values
4. **Visual feedback:** Active elements use brighter colors, inactive use dimmer
5. **Alignment:** All text centered or left-aligned consistently per page

**Implementation Example (ui_common.c):**
```c
// Before inconsistent spacing
draw_text_box(10, 20, 220, &FONT_L, "BR-DRUM", C_HI, 1);

// After consistent 8px grid
#define UI_MARGIN_X 8
#define UI_HEADER_HEIGHT 32
draw_text_box(UI_MARGIN_X, UI_HEADER_HEIGHT + 8, 240 - (2 * UI_MARGIN_X), &FONT_L, "BR-DRUM", C_HI, 1);
```

**Verification:**
```bash
# Capture screenshots of all pages before/after
cd /home/julesd/dinghy
tests/run_host.sh tests/ui_audit.script
# Compare visually: old vs new screenshots
```

**Commit:**
```bash
git add platforms/fm1/firmware/ui_*.c
git commit -m "style: refine UI spacing, colors, and typography for professional look"
```

---

#### Task 6: Synthesis Quality A/B Comparison
**Time:** 25 minutes  
**Files:** `docs/synthesis_comparison.md` (new file)

**Purpose:** Document how current synthesis compares to reference drum machines.

**Method:**
1. Record BR-DRUM output for each drum type
2. Compare against TR-808/909/606 reference recordings (from YouTube or samples)
3. Note differences in: envelope shape, frequency content, noise character, decay time
4. Identify top 3 synthesis improvements per drum type

**Template:**
```markdown
# Synthesis Quality Comparison

## Kick Drum
- **BR-DRUM 808:** Sine sweep 60→45Hz, 500ms decay
- **Reference TR-808:** Sine sweep 55→40Hz, 600ms decay, slight saturation
- **Difference:** BR-DRUM decay slightly short, lacks saturation warmth
- **Improvement:** Add soft clipping stage, extend decay to 600ms

## Snare Drum
[...]

## Hi-Hat Closed
[...]
```

**Commit:**
```bash
git add docs/synthesis_comparison.md
git commit -m "docs: synthesis quality comparison against references"
```

---

#### Task 7: Error Handling & Edge Cases Audit
**Time:** 20 minutes  
**Files:** `platforms/fm1/firmware/brdrum_fm1.c`, `row_sequencer.c`

**Purpose:** Ensure robust behavior under unusual conditions.

**Edge Cases to Test:**
1. What happens if PLAY pressed during kit switch?
2. What if MIDI note arrives when transport stopped?
3. What if all 10 drums trigger simultaneously (CPU spike)?
4. What if BPM set to extreme values (30, 300)?
5. What if encoder turned rapidly during parameter edit?

**Add guards:**
```c
// Example: Prevent kit switch during active playback
void on_kit_select(int new_kit) {
    if (clk_run) {
        // Option A: Stop transport first
        clk_stop();
        // Option B: Queue change for next beat
        pending_kit_change = new_kit;
    }
    current_kit = new_kit;
}
```

**Commit:**
```bash
git add platforms/fm1/firmware/*.c
git commit -m "fix: handle edge cases in transport/kit/MIDI interactions"
```

---

### Phase 3: Feature Completion (Tasks 8-10)

#### Task 8: Implement Pattern Save/Load
**Time:** 40 minutes  
**Files:** `platforms/fm1/firmware/store.h`, `brdrum_fm1.c`

**Purpose:** Allow users to save their patterns and reload after power cycle.

**Implementation:**
```c
// In store.h, add pattern slot
#define PATTERN_SLOT_MAX 8
typedef struct {
    uint8_t valid;
    uint8_t kit;
    uint8_t bpm;
    uint16_t pattern[16][10];  // 16 steps × 10 drums
} pattern_slot_t;

// In brdrum_fm1.c, add save/load functions
static void pattern_save(int slot) {
    pattern_slot_t p = {.valid=1, .kit=current_kit, .bpm=current_bpm};
    for (int s=0; s<16; s++)
        for (int d=0; d<10; d++)
            p.pattern[s][d] = row_seq_get_step(&row_seq, s, d);
    
    slot_save(slot, &p, sizeof(p));
}

static void pattern_load(int slot) {
    pattern_slot_t p;
    if (slot_load(slot, &p, sizeof(p)) == 0 && p.valid) {
        current_kit = p.kit;
        current_bpm = p.bpm;
        for (int s=0; s<16; s++)
            for (int d=0; d<10; d++)
                row_seq_set_step(&row_seq, s, d, p.pattern[s][d]);
    }
}
```

**UI Integration:** Add SAVE/LOAD buttons to SETTINGS page.

**Commit:**
```bash
git add platforms/fm1/firmware/*.c platforms/fm1/firmware/*.h
git commit -m "feat: implement pattern save/load with 8 slots"
```

---

#### Task 9: Add MIDI Clock Sync Indicator
**Time:** 15 minutes  
**Files:** `platforms/fm1/firmware/ui_common.c`

**Purpose:** Visual feedback when external MIDI clock is syncing.

**Implementation:**
```c
// In ui_draw_header() or PERFORMANCE page
void draw_clock_sync_indicator(void) {
    if (clk_ext_quarter != 0) {
        // External clock detected: show blinking dot
        static uint32_t blink_counter = 0;
        blink_counter++;
        uint16_t color = (blink_counter / 10) % 2 ? C_AMB : C_DIM;
        lcd_fill(220, 8, 8, 8, color);  // Top-right corner
    }
}
```

**Commit:**
```bash
git add platforms/fm1/firmware/ui_common.c
git commit -m "feat: add MIDI clock sync indicator LED"
```

---

#### Task 10: Create User Manual
**Time:** 30 minutes  
**Files:** `docs/user_manual.md` (new file)

**Purpose:** Help new users operate the drum machine.

**Sections:**
1. Quick Start (5-minute setup)
2. Button Reference (all 14 buttons + 7 encoders)
3. Kit Selection Guide
4. Sequencing Basics (Euclidean, Turing, Random modes)
5. MIDI Configuration
6. Troubleshooting FAQ

**Commit:**
```bash
git add docs/user_manual.md
git commit -m "docs: comprehensive user manual"
```

---

## Tests / Validation

### For Each Code Task:
1. **Write failing test first** (if applicable)
2. **Run test to verify failure**
3. **Implement minimal fix**
4. **Run test to verify pass**
5. **Build firmware:** `cd platforms/fm1 && ./build_firmware.sh`
6. **Test in emulator** (visual + audio check)
7. **Commit with descriptive message**

### For UI Tasks:
- Capture before/after screenshots using `tests/ui_audit.script`
- Verify all 7 pages render correctly
- Check text readability at 240×240 resolution

### For Audio Tasks:
- Generate WAV files for each kit
- Run `tests/audio_quality_test.py` to verify metrics
- Listen for audible differences between kits

### For Integration:
- Full end-to-end test: Boot → Select Kit → Enter Pattern → Play → Save → Power Cycle → Load
- Verify no regressions in existing functionality

---

## Risks, Tradeoffs, and Open Questions

### Risks:
1. **Emulator unreliability:** If fm1-emu has bugs, may waste time debugging phantom issues
   - *Mitigation:* Focus on host tests first, use emulator only for final verification
   
2. **Hardware unavailability:** Can't test on real FM-1 until user provides access
   - *Mitigation:* Maximize host test coverage, create comprehensive hardware checklist

3. **Scope creep:** "Product quality" is subjective, easy to keep polishing forever
   - *Mitigation:* Define concrete acceptance criteria upfront, ship when met

### Tradeoffs:
- **Performance vs Features:** More synthesis options = higher CPU usage
  - *Decision:* Prioritize stability over feature count; optimize later if needed
  
- **Code clarity vs Speed:** Refactoring takes time but prevents future bugs
  - *Decision:* Refactor opportunistically, don't block progress for perfection

### Open Questions:
1. Should pattern save/load support USB export/import? (defer to v2)
2. Do we need multiple banks of patterns? (current: 8 slots, probably sufficient)
3. What's the minimum viable product definition? (all tasks above = MVP+)
4. When does hardware testing become blocking vs nice-to-have? (after Phase 1 complete)

---

## Success Criteria

This plan is complete when:
- ✅ Emulator audio verified working (or root cause identified and documented)
- ✅ All UI pages look professional (consistent spacing, colors, typography)
- ✅ Synthesis quality matches or exceeds references (objective metrics + subjective listening)
- ✅ Hardware test checklist prepared and ready for FM-1 access
- ✅ User manual written covering all features
- ✅ Pattern save/load implemented and tested
- ✅ All 10 tasks committed with passing builds

**Estimated Total Time:** ~4 hours focused work across multiple sessions  
**Priority Order:** Tasks 1-4 (verification) → Tasks 5-7 (polish) → Tasks 8-10 (features)