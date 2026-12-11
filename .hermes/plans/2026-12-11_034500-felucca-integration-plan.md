# BR-DRUM Integration Plan: Felucca Best Practices

## Goal

Integrate proven patterns from Felucca firmware into BR-DRUM to fix audio timing issues, improve UI responsiveness, and create a well-balanced drum machine firmware with correct ISR settings, MIDI handling, screen designs, and button mappings.

## Current Context / Assumptions

**BR-DRUM Current State:**
- Built on Dinghy framework (platform.c provides hardware abstraction)
- Audio ISR uses HALF_FRAMES=256 (5.8ms buffer at 44.1kHz)
- MIDI polling happens in main loop (`midi_poll(0)` at line 1218 of brdrum_fm1.c)
- Host test harness compiles Dinghy's default `dinghy.c`, NOT our BR-DRUM code
- When compiled directly for host mode, BR-DRUM produces silence
- All 13 drum types show ~98ms delay before sound starts (from earlier analysis of Dinghy default)
- UI has 7 pages: BOOT, PERFORMANCE, KIT_SELECT, DRUM_EDITOR, SEQUENCER, FX, SETTINGS

**Felucca Strengths to Learn From:**
- Lower latency audio configuration (fm1-emu v0.5.1 mentions 12ms on Windows with WASAPI)
- Proper MIDI polling from timer interrupt context (not main loop)
- Screen layouts using MvaveFM1-Designer structured format
- Button layer system ("hold for temporary map, double-tap to keep open")
- Performance optimizations tracked in issues (#24, #88)

**Key Constraints:**
- Cannot move MIDI processing into audio ISR (user constraint)
- Must work within Dinghy framework architecture
- No FPU, no malloc in audio path, fixed-point Q15/Q12 only
- FM-1 hardware: JieLi AC791N @ 240MHz, 96KB .data/.bss + 336KB .pool

**Assumptions:**
- The 98ms delay observed earlier was from Dinghy's default implementation, not BR-DRUM specifically
- Our actual BR-DRUM firmware may have different timing characteristics when tested properly
- Felucca's patterns are adaptable to Dinghy framework without major architectural changes
- Host test harness needs fixing before we can validate any changes

---

## Architecture / Proposed Approach

**Three-phase integration strategy:**

1. **Fix Testing Infrastructure First**: Create proper host test harness for BR-DRUM so we can actually validate changes before committing them. This is the blocker preventing all other work.

2. **Audit Felucca Patterns**: Systematically extract audio ISR configuration, MIDI polling strategy, UI layout conventions, and button mapping patterns from Felucca codebase/documentation.

3. **Incremental Integration**: Apply learned patterns one at a time with TDD cycle for each change, starting with highest-impact fixes (audio timing, then UI, then polish).

**Deliverables:**
- Working host test harness for BR-DRUM (`tests/run_brdrum_host.sh`)
- Audio ISR configuration audit report
- MIDI processing optimization (without moving to ISR)
- Improved screen designs following Felucca layout patterns
- Standardized button mappings across all pages
- Updated user documentation

---

## Step-by-Step Tasks

### Phase 1: Fix Testing Infrastructure (Tasks 1-3)

#### Task 1: Create BR-DRUM Host Test Harness
**Time:** 15 minutes  
**Files:** `tests/run_brdrum_host.sh` (new file), verify compilation works

**Problem:** Current `tests/run_host.sh` compiles `dinghy.c`, not our firmware. We need to compile `brdrum_fm1.c` directly.

**Steps:**
1. Copy existing `run_host.sh` as template
2. Change source file from `firmware/src/dinghy.c` to `/home/julesd/Work/BR-Drum/platforms/fm1/firmware/brdrum_fm1.c`
3. Add include path for BR-DRUM firmware directory
4. Test compilation succeeds

**Code:**
```bash
#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Run BR-DRUM firmware on this computer: build/host/brdrum.wav and screens as PNG.
set -e
cd "$(dirname "$0")/.."
mkdir -p build/host

BRDRUM_FIRMWARE="/home/julesd/Work/BR-Drum/platforms/fm1/firmware"

cc -O2 -Wall -Wno-unused-function \
   -DDINGHY_HOST \
   -DAPP_VER=\"test\" \
   -Ifirmware/hal \
   -Ifirmware/src \
   -Ifirmware/gen \
   -I"$BRDRUM_FIRMWARE" \
   -o build/host/brdrum_test \
   "$BRDRUM_FIRMWARE/brdrum_fm1.c"

build/host/brdrum_test build/host/brdrum_test ${1:+"$1"}

python3 - <<'PY'
import sys
from pathlib import Path
from PIL import Image
for p in sorted(Path("build/host").glob("brdrum_test-*.ppm")):
    Image.open(p).resize((480, 480), Image.NEAREST).save(p.with_suffix(".png"))
    p.unlink()
    print("screen ->", p.with_suffix(".png"))
PY
```

**Verification:**
```bash
chmod +x tests/run_brdrum_host.sh
tests/run_brdrum_host.sh tests/debug_trigger.script
# Expected: Compiles successfully, produces brdrum_test.wav and PNG files
ls -lh build/host/brdrum_test*
# Should see .wav file and .png screenshots
```

**Commit:**
```bash
git add tests/run_brdrum_host.sh
git commit -m "test: add BR-DRUM specific host test harness

Previous run_host.sh compiled Dinghy's default dinghy.c, not our firmware.
This script compiles brdrum_fm1.c directly with correct include paths."
```

---

#### Task 2: Diagnose Silence in Host Mode
**Time:** 20 minutes  
**Files:** `platforms/fm1/firmware/brdrum_fm1.c` (investigation only)

**Problem:** When BR-DRUM is compiled for host mode, it produces complete silence. Need to understand why.

**Steps:**
1. Run new test harness with simple MIDI trigger script
2. Check if WAV file has any non-zero samples
3. Add debug printf statements (if available in host mode) or inspect initialization code
4. Identify whether issue is: missing init, wrong voice routing, or platform.c incompatibility

**Commands:**
```bash
# Create minimal test script
cat > /tmp/test_kick.script << 'EOF'
100 keys 36
500 shot
600 end
EOF

# Run with new harness
tests/run_brdrum_host.sh /tmp/test_kick.script

# Analyze output
python3 << 'PY'
import scipy.io.wavfile as wav
import numpy as np
sr, data = wav.read('build/host/brdrum_test.wav')
print(f"Duration: {len(data)/sr:.3f}s")
print(f"Peak: {np.max(np.abs(data))}")
print(f"Non-zero samples: {np.count_nonzero(data)}/{len(data)}")
if np.max(np.abs(data)) == 0:
    print("❌ COMPLETELY SILENT - initialization or routing issue")
else:
    print("✓ Sound detected, analyze envelope next")
PY
```

**Expected Outcome:** Either identify the silence cause OR confirm it's a known limitation requiring hardware/emulator testing.

**Documentation:** Create `docs/host_test_limitations.md` documenting findings.

---

#### Task 3: Set Up Emulator Testing Workflow
**Time:** 10 minutes  
**Files:** Documentation update only

**Problem:** If host mode doesn't work, we need reliable emulator testing path.

**Steps:**
1. Verify `webapp/emulator/brdrum.fwsc` is current build
2. Document how to load into fm1-emu (updated version with lower latency)
3. Create checklist for manual emulator testing
4. Note any emulator-specific quirks

**Code:**
```markdown
# docs/emulator_testing.md

## Loading BR-DRUM in fm1-emu

1. Open https://joakimeriksson.github.io/fm1-emu/ (or local native build)
2. Click "Load Firmware" and select `webapp/emulator/brdrum.fwsc`
3. Wait for boot screen to appear
4. Test MIDI input via browser Web MIDI API or computer keyboard

## Manual Test Checklist
- [ ] Boot screen displays correctly
- [ ] Press SEL navigates to KIT_SELECT page
- [ ] Trigger kick drum (key 36 or MIDI note 36) - should hear immediate sound
- [ ] Verify no 98ms delay (sound starts within 5ms of trigger)
- [ ] Test all 7 UI pages render correctly
- [ ] Check button mappings work as expected

## Known Emulator Issues
- Chrome may show black screen (use Firefox or Opera)
- Audio latency varies by browser/OS configuration
- Some MIDI controllers may not map correctly
```

**Commit:**
```bash
git add docs/emulator_testing.md
git commit -m "docs: add emulator testing workflow and checklist"
```

---

### Phase 2: Audit Felucca Patterns (Tasks 4-6)

#### Task 4: Research Felucca Audio ISR Configuration
**Time:** 15 minutes  
**Files:** `docs/research/felucca_audio_patterns.md` (new file)

**Goal:** Understand how Felucca configures audio buffers, latency, and MIDI timing.

**Research Questions:**
- What HALF_FRAMES value does Felucca use? (Dinghy uses 256 = 5.8ms)
- Does Felucca poll MIDI from timer interrupt or main loop?
- How does Felucca handle voice triggering latency?
- What audio buffer sizes work well on actual hardware?

**Sources:**
- https://github.com/hugelton/Felucca (main repo)
- https://github.com/hugelton/Felucca/wiki/Features
- fm1-emu technical report: https://joakimeriksson.github.io/fm1-emu/fm1-emu-report.pdf
- Felucca issues #24, #88 (performance optimizations)

**Output Format:**
```markdown
# Felucca Audio Patterns Research

## Buffer Configuration
- HALF_FRAMES: [value] ([latency] ms at 44.1kHz)
- Rationale: [why this size]

## MIDI Processing Strategy
- Polling location: [timer ISR / main loop / hybrid]
- Latency characteristics: [measured or documented values]
- Voice trigger mechanism: [description]

## Lessons for BR-DRUM
1. [Specific recommendation with justification]
2. [Another recommendation]

## Code References
- File: [path in Felucca repo]
- Key functions: [names]
```

**Commit:**
```bash
git add docs/research/felucca_audio_patterns.md
git commit -m "docs: research Felucca audio ISR and MIDI patterns"
```

---

#### Task 5: Document Felucca UI Layout Conventions
**Time:** 15 minutes  
**Files:** `docs/research/felucca_ui_patterns.md` (new file)

**Goal:** Extract screen design principles and button mapping strategies from Felucca.

**Research Areas:**
- Screen layout structure (header/knob cards/footer pattern mentioned in MvaveFM1-Designer)
- Button layer system ("hold for temporary map, double-tap to keep open")
- Navigation flow between pages
- Visual feedback patterns (LEDs, highlights, animations)

**Sources:**
- https://fuleo.github.io/fm1-guide/felucca.html (beginner guide)
- https://github.com/Quixotic7/MvaveFM1-Designer (layout designer tool)
- Felucca wiki Features page

**Output:** Structured document with actionable recommendations for BR-DRUM UI improvements.

---

#### Task 6: Analyze Felucca Button Mapping Strategy
**Time:** 10 minutes  
**Files:** Append to `docs/research/felucca_ui_patterns.md`

**Goal:** Understand how Felucca maps physical buttons to functions across different contexts.

**Questions:**
- Are buttons context-sensitive (different function per page)?
- How are modifier keys/layers handled?
- What's the standard for HOME/BACK navigation?
- How are encoders assigned (absolute vs relative, acceleration)?

**Deliverable:** Button mapping table showing Felucca's approach vs BR-DRUM's current implementation.

---

### Phase 3: Incremental Integration (Tasks 7-12)

#### Task 7: Fix Audio Timing Based on Research Findings
**Time:** 30 minutes  
**Files:** `platforms/fm1/firmware/brdrum_fm1.c`, possibly `platform.c` if needed

**Precondition:** Task 4 complete (Felucca audio research done)

**Approach:** Apply findings from research to BR-DRUM's audio configuration. Do NOT move MIDI to ISR (user constraint). Instead:
- Adjust HALF_FRAMES if research suggests different value improves latency
- Optimize main loop MIDI polling frequency
- Add voice pre-triggering or scheduling if applicable
- Document any tradeoffs

**TDD Cycle:**
1. Write test that measures time from MIDI note to first non-zero sample
2. Run test with current code (expect ~98ms delay based on earlier analysis)
3. Apply changes based on Felucca patterns
4. Re-run test, verify improvement
5. Commit with before/after measurements

**Verification Command:**
```bash
tests/run_brdrum_host.sh tests/audio_latency_test.script
python3 << 'PY'
import scipy.io.wavfile as wav
import numpy as np
sr, data = wav.read('build/host/brdrum_test.wav')
non_zero = np.nonzero(data)[0]
if len(non_zero) > 0:
    delay_ms = non_zero[0] / sr * 1000
    print(f"Audio latency: {delay_ms:.1f} ms")
    assert delay_ms < 20, f"Latency too high: {delay_ms}ms (target <20ms)"
    print("✓ Latency acceptable")
else:
    print("❌ Still silent - fix initialization first")
PY
```

---

#### Task 8: Improve UI Screen Designs Following Felucca Patterns
**Time:** 45 minutes  
**Files:** `platforms/fm1/firmware/ui_*.c` files (multiple)

**Precondition:** Task 5 complete (Felucca UI research done)

**Approach:** Redesign screens to follow Felucca's structured layout pattern:
- Consistent header with page title and status indicators
- Knob card sections showing parameter values
- Footer with context-aware button hints
- Better use of 240x240 display real estate

**Implementation Order:**
1. Start with PERFORMANCE page (most visible)
2. Then KIT_SELECT, SEQUENCER, DRUM_EDITOR
3. Finally FX and SETTINGS pages

**Each Page Update Includes:**
- Screenshot before/after
- Updated layout code
- Verification that text doesn't overflow
- Check contrast/readability on actual display

---

#### Task 9: Standardize Button Mappings Across Pages
**Time:** 30 minutes  
**Files:** `platforms/fm1/firmware/ui_common.c`, individual page files

**Precondition:** Task 6 complete (Felucca button research done)

**Approach:** Implement consistent button behavior:
- HOME always goes back one level
- Context-sensitive buttons show current function in footer
- Encoder assignments standardized (KNOB1=select, KNOB2-4=parameters)
- Add visual indicators for active modifiers/layers if applicable

**Testing:** Navigate through all pages verifying buttons work as documented.

---

#### Task 10: Optimize MIDI Processing Without Moving to ISR
**Time:** 25 minutes  
**Files:** `platforms/fm1/firmware/brdrum_fm1.c` (main loop section)

**Precondition:** Task 4 complete (understand Felucca's approach within constraints)

**Approach:** Since we can't move MIDI to audio ISR, optimize within main loop:
- Increase polling frequency if safe
- Prioritize note-on/off events over CC messages
- Add event queue to prevent dropped notes during heavy UI redraws
- Measure impact on CPU usage

**Constraint Check:** Ensure changes don't violate "no MIDI in audio ISR" rule.

---

#### Task 11: Update User Documentation with New Features
**Time:** 20 minutes  
**Files:** `docs/user_manual.md`

**Approach:** Document all improvements from this integration effort:
- New screen layouts with screenshots
- Updated button reference table
- Audio latency improvements (if measurable)
- Any new features added during integration

---

#### Task 12: Create Integration Summary Report
**Time:** 15 minutes  
**Files:** `docs/felucca_integration_summary.md` (new file)

**Content:**
- What was learned from Felucca
- What changes were implemented
- Before/after metrics where applicable
- Remaining gaps or future work items
- Recommendations for ongoing maintenance

---

## Tests / Validation

### For Each Code Task:
1. **Build verification**: `cd platforms/fm1 && ./build_firmware.sh` exits 0
2. **Host test** (if harness working): Run relevant test script, check output
3. **Emulator test**: Load firmware in fm1-emu, manually verify functionality
4. **Visual check**: Capture screenshot, confirm UI renders correctly
5. **Latency check**: Measure audio response time where applicable

### Integration Validation:
- All 7 UI pages navigate correctly
- All 13 drum types produce sound (once timing is fixed)
- Button mappings consistent across pages
- No regressions in existing functionality
- Documentation matches actual behavior

### Success Criteria:
- ✅ Host test harness works for BR-DRUM specifically
- ✅ Audio latency reduced below 20ms (or documented why not possible)
- ✅ UI screens follow Felucca-inspired layout patterns
- ✅ Button mappings standardized and documented
- ✅ User manual updated with all changes
- ✅ Integration summary report created

---

## Risks, Tradeoffs, and Open Questions

### Risks:
1. **Host mode may remain broken**: If BR-DRUM fundamentally incompatible with host test infrastructure, we're limited to emulator/hardware testing only.
   - *Mitigation*: Prioritize emulator workflow documentation; accept host mode as nice-to-have.

2. **Felucca patterns may not translate directly**: Different architectural assumptions could make direct adoption problematic.
   - *Mitigation*: Adapt concepts rather than copy code; document incompatibilities.

3. **Audio timing fixes may require framework changes**: Dinghy's platform.c may impose constraints we can't easily work around.
   - *Mitigation*: Focus on app-level optimizations first; escalate to framework level only if necessary.

4. **UI redesign could introduce regressions**: Changing layout code risks breaking existing functionality.
   - *Mitigation*: Incremental changes with testing after each page update.

### Tradeoffs:
- **Testing infrastructure vs feature development**: Fixing host tests takes time but enables faster iteration later.
  - *Decision*: Worth it — without reliable testing, all other work is guesswork.

- **Felucca fidelity vs BR-DRUM identity**: Adopting too many Felucca patterns could dilute BR-DRUM's focused drum machine character.
  - *Decision*: Learn principles, not literal implementations; maintain drum-machine simplicity.

- **Performance vs maintainability**: Aggressive optimizations might make code harder to understand.
  - *Decision*: Prefer clear, documented solutions over clever tricks unless performance critical.

### Open Questions:
1. Why does BR-DRUM produce silence in host mode while Dinghy default works? (Task 2 will answer)
2. Can we achieve <20ms latency without moving MIDI to ISR? (Task 7 will explore)
3. Which Felucca UI patterns are essential vs optional for drum machine use case? (Tasks 5-6 will clarify)
4. Should we contribute fixes back to Dinghy framework if issues are there? (Future consideration)

---

## Estimated Timeline

- **Phase 1 (Testing Infrastructure)**: ~45 minutes (Tasks 1-3)
- **Phase 2 (Felucca Research)**: ~40 minutes (Tasks 4-6, can run parallel via subagents)
- **Phase 3 (Integration)**: ~2.5 hours (Tasks 7-12, sequential due to dependencies)

**Total**: ~3.5 hours focused work

**Priority Order**: Tasks 1-3 MUST complete before Phase 3 can begin effectively. Tasks 4-6 can run in parallel with Task 1-3 via delegation.

---

## Next Steps After This Plan

1. Review plan with stakeholder for approval/adjustments
2. Execute Phase 1 (testing infrastructure) immediately — this unblocks everything else
3. Dispatch research tasks (4-6) to subagents in parallel
4. Begin Phase 3 integration once research complete and testing validated
5. Create GitHub issues for any blockers discovered during implementation
6. Update this plan document with actual findings and deviations

---

**Plan Created**: 2026-12-11  
**Author**: Hermes Agent  
**Status**: Ready for execution upon approval