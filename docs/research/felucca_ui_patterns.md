# Felucca FM-1 Firmware UI Patterns Research

**Date**: 2026-12-11  
**Purpose**: Extract screen layout principles and button mapping strategies from Felucca firmware to improve BR-DRUM's interface design.

---

## Executive Summary

Felucca is a multi-engine synthesizer firmware for the M-VAVE FM-1 that demonstrates sophisticated UI patterns optimized for hardware constraints (240×240 display, limited physical controls). This research identifies key design principles that can be applied to BR-DRUM's drum machine interface.

**Key Findings:**
- Layered button system with temporary/quick access patterns
- Context-sensitive knob assignments across pages
- Flat UI with visual feedback through LED states and footer hints
- Hierarchical navigation with clear HOME/BACK conventions
- Encoder acceleration for fast parameter adjustment

---

## 1. Screen Layout Structure

### Felucca's Standard Layout Pattern

Felucca uses a consistent three-zone layout (documented in MvaveFM1-Designer):

```
┌─────────────────────────────────────┐
│           HEADER (optional)         │  ← Engine name, sound type, status
├─────────────────────────────────────┤
│                                     │
│    KNOB CARDS (4 horizontal bars)   │  ← One per physical knob (KNOB 1-4)
│    • Name label (left)              │     Each card shows: name + current value
│    • Value display (right)          │     Cards are tinted by knob color
│                                     │
├─────────────────────────────────────┤
│           FOOTER                    │  ← Context hints, help text, status
└─────────────────────────────────────┘
```

**Design Principles:**
- **Header**: Shows global context (engine type, sound name, transport state)
- **Knob Cards**: Four full-width bars, one per physical encoder, showing parameter name and current value
- **Footer**: Contextual help hints that appear for ~2 seconds when page changes, then fade

### BR-DRUM Current Implementation

BR-DRUM's PERFORMANCE page shows:
- Step indicator (16-step position tracker)
- Transport status (PLAY/STOP)
- BPM display (bottom left)
- Pattern slot indicator (bottom right)

**Gap**: No systematic knob card layout. Encoders are context-sensitive but their current assignments aren't visually labeled on-screen.

---

## 2. Button Layer System

### Felucca's "Hold for Temporary Map" Pattern

Felucca implements a **dual-mode button system**:

#### Mode 1: Hold (Temporary Layer)
- **Action**: Press and hold a button (FX, GLO, SCL, EDIT, REC, SEQ)
- **Effect**: Reveals a temporary map of alternative functions for keys and knobs
- **Release**: Let go to close the layer immediately
- **Use case**: Quick access to secondary controls without leaving current page

#### Mode 2: Double-Tap (Persistent Layer)
- **Action**: Double-tap the same button
- **Effect**: Keeps the layer open without holding
- **Close**: Tap the button again to dismiss
- **Use case**: Extended interaction with temporary controls

**Example Quick Layers:**
- **Hold FX**: Access effect parameters on knobs instead of main page controls
- **Hold GLO**: Global settings shortcuts (volume, MIDI config)
- **Hold SCL**: Scale/transposition quick access
- **Hold EDIT**: Parameter editing shortcuts
- **Hold REC**: Recording layer with transport controls
- **Hold SEQ**: Sequencer pattern editing shortcuts

### BR-DRUM Current Implementation

BR-DRUM uses single-mode buttons:
- `SEL`: Enter KIT_SELECT page
- `EDIT`: Enter DRUM_EDITOR page
- `SEQ`: Enter SEQUENCER page
- `FX`: Enter EFFECTS page
- `GLO`: Enter SETTINGS page

**Gap**: No temporary layer system. All secondary functions require full page navigation.

---

## 3. Navigation Flow Between Pages

### Felucca's Page Cycling Pattern

**Core Principle**: "Tap a button for its page, and tap it again for the next page"

#### Example: HOME Button Cycles Through Multiple Views
```
HOME (tap) → HOME page
HOME (tap again) → MIXER page  
HOME (tap again) → CLOCK page
HOME (tap again) → Back to HOME page
```

This creates a **rotating stack** of related pages accessible via the same button.

### Menu Navigation Hierarchy

Felucca's menu system uses:
- **Hold HOME**: Opens main MENU
- **ALGORITHM knob**: Selects tab (horizontal navigation)
- **PRESETS knob**: Selects row within tab (vertical navigation)
- **OCT+/OCT−**: Adjusts selected value
- **Any KNOB 1-4**: Also adjusts values

**Navigation Flow:**
```
MENU (hold HOME)
  ├─ Tab 1 (ALGORITHM selects)
  │   ├─ Row 1 (PRESETS selects)
  │   ├─ Row 2
  │   └─ Row N
  ├─ Tab 2
  └─ Tab N
```

### BACK/CONFIRM Convention

Felucca uses octave buttons for dialog navigation:
- **OCT+**: Confirms action (equivalent to "OK" or "Enter")
- **OCT−**: Goes back (equivalent to "Cancel" or "Escape")
- **SAVE (hold)**: One-step undo

This provides consistent confirmation/cancellation across all pages and dialogs.

### BR-DRUM Current Implementation

BR-DRUM has dedicated buttons for each major page:
- Each button opens one specific page
- `HOME` returns to PERFORMANCE page from any sub-page
- No page cycling or rotating stacks
- No systematic BACK/CONFIRM convention using existing buttons

**Gap**: Navigation requires more button presses; no quick access to related pages.

---

## 4. Visual Feedback Patterns

### LED States

Felucca implements **three-tier LED feedback**:

1. **Idle Glow**: Buttons and keys glow dim when idle (configurable: OFF, DIM LO, DIM HI, INV)
   - Purpose: Panel visibility in dark environments
   - Setting: MENU > LEDS

2. **Active Highlight**: Currently selected items use bright/themed colors
   - Selected row in list views
   - Active page indicator
   - Current knob assignment

3. **Animation Feedback**: 
   - Step indicators animate during playback
   - Parameter changes show visual pulse
   - Page transitions have subtle animations

### Footer Help Hints

**Automatic Contextual Help:**
- When a page opens, footer shows hint for ~2 seconds
- Format: "[BUTTON_NAME] ACTION [BUTTON_NAME] ACTION"
- Example on HOME page: `[PRESETS] SOUND [HOME] HOLD: MENU`
- Quick tap of HELP button toggles persistent display

**MENU > SYSTEM > HELP Setting:**
- OFF (default): Hints appear briefly on page change only
- ON: Hints remain visible until dismissed

### Color Palettes

Felucca supports **10 color palettes**:
- Each palette defines 5 colors: BG, SURF, TEXT, THEME, ACCENT
- Includes: default, grayscale, black/white, high contrast, NIGHT mode
- All screen elements derive colors from these base values

### BR-DRUM Current Implementation

BR-DRUM has:
- Step indicator with color-coding by active row
- Transport status display
- Context-aware navigation hints at bottom of screen
- Example hints: "PLAY:START/STOP REC:RECORD", "SEL:SELECT HOME:BACK"

**Strength**: Already implements footer hints similar to Felucca's HELP system.

**Gap**: No idle LED glow system; limited color palette options.

---

## 5. Context-Sensitive Button Mapping

### Felucca's Approach

Buttons maintain **consistent primary functions** but gain **secondary context-sensitive roles**:

#### Example: KNOB Assignments Across Pages

| Page | KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
|------|--------|--------|--------|--------|
| HOME | Engine Param 1 | Engine Param 2 | Engine Param 3 | Engine Param 4 |
| ENV (Envelope) | Attack | Decay | Sustain | Release |
| LFO | Rate | Depth | Waveform | Sync |
| FX | Effect 1 Mix | Effect 2 Mix | Effect 1 Param | Effect 2 Param |
| MENU | Value Adjust | Tab Select | Row Select | Scroll |

**Key Pattern**: Knobs always edit the "current focus" of the page.

### Quick Layer Override

When holding a quick layer button (e.g., HOLD FX):
- Knob assignments temporarily change to effect-specific parameters
- Key assignments may also change (e.g., keys become effect selectors)
- Releasing the button restores original mappings

### BR-DRUM Current Implementation

BR-DRUM has context-sensitive KNOB1-4:
- **PERFORMANCE**: MASTER volume + 3 unused
- **KIT_SELECT**: KNOB1 scrolls kit list
- **SEQUENCER**: Mode-specific parameters (pulses, steps, probability, etc.)
- **DRUM_EDITOR**: Individual drum parameters

**Strength**: Already implements context-sensitive encoding.

**Gap**: No visual indication of current knob assignments on-screen (no knob cards).

---

## 6. Encoder Assignment Conventions

### Felucca's Encoder Modes

Felucca supports two encoder modes:

#### Mode 1: Absolute (Default)
- Each detent click moves parameter by fixed increment
- Parameter position maps directly to physical knob position
- Example: Tempo knob with 24 steps over 20-300 BPM range
  - One click = ~12 BPM change
  - Knob at 50% = 160 BPM

#### Mode 2: Relative/Stepped
- Knobs send incremental messages (+n or -n)
- Parameter value independent of physical knob position
- Better for endless encoders or fine adjustment

### Acceleration System

Felucca implements **speed-based acceleration** (added in v1.4):

**Acceleration Curve:**
- Slow turn (< 25ms per detent): 1 step per click
- Medium turn (~20 clicks/sec): x2 speed multiplier
- Fast turn (~40 clicks/sec): x4 speed multiplier
- Very fast (> 60 clicks/sec): Up to x8 on wide value ranges

**Purpose**: Allows rapid parameter sweeps while maintaining precision for fine adjustments.

**Setting**: MENU > ACCEL ON (default enabled)

### BR-DRUM Current Implementation

BR-DRUM uses encoders without documented acceleration:
- Standard detent-based input
- No speed detection or multipliers
- Fixed step sizes per page

**Gap**: No acceleration system for fast parameter changes.

---

## 7. HOME/BACK Navigation Standard

### Felucca's Convention

**HOME Button Roles:**
1. **Tap**: Navigate to HOME page (or cycle through related pages)
2. **Hold**: Open MENU system
3. **On sub-pages**: Return to previous page or cancel dialog

**OCT+/OCT− Roles in Dialogs:**
- **OCT+**: Confirm/accept current selection
- **OCT−**: Cancel/go back without saving

**SAVE Button:**
- **Tap**: Save current state
- **Hold**: Undo last action (one-step undo)

### Navigation Hierarchy

```
ROOT LEVEL
  │
  ├─ HOME page (default view)
  ├─ Direct pages (FX, GLO, SCL, EDIT, SEQ, etc.)
  │
  SUB-PAGES (accessed from direct pages)
  │
  ├─ Parameter detail views
  ├─ List selections
  └─ Dialog confirmations
  
MENU SYSTEM (hold HOME from anywhere)
  │
  ├─ Tabs (horizontal navigation via ALGORITHM)
  └─ Rows (vertical navigation via PRESETS)
```

### BR-DRUM Current Implementation

BR-DRUM:
- `HOME` button returns to PERFORMANCE page from any sub-page
- No hold functionality for MENU access
- No systematic OCT+/OCT− convention for dialogs
- Settings accessed via dedicated `GLO` button

**Gap**: No quick menu access; inconsistent back/cancel behavior.

---

## Actionable Recommendations for BR-DRUM

### High Priority (Quick Wins)

#### 1. Add Knob Cards to All Pages
**What**: Display four horizontal bars showing current KNOB1-4 assignments and values  
**Why**: Users can see what each encoder does without memorizing page-specific mappings  
**Implementation**:
```c
// Add to draw_page() function
void draw_knob_cards(void) {
    const char* knob_names[4] = get_current_knob_assignments();
    int knob_values[4] = get_current_knob_values();
    
    for (int i = 0; i < 4; i++) {
        // Draw card background
        draw_rect(0, y_offset + (i * 24), 240, 20, KNOB_COLORS[i]);
        
        // Draw knob name (left)
        draw_text(knob_names[i], 5, y_offset + (i * 24) + 12);
        
        // Draw current value (right)
        draw_number(knob_values[i], 200, y_offset + (i * 24) + 12);
    }
}
```

#### 2. Implement HOME Button Cycling
**What**: Make HOME cycle through PERFORMANCE → KIT_SELECT → SEQUENCER → back to PERFORMANCE  
**Why**: Reduces button presses for common workflows  
**Implementation**:
```c
void handle_home_button(void) {
    static int home_cycle_state = 0;
    
    if (button_just_pressed(HOME)) {
        home_cycle_state = (home_cycle_state + 1) % 3;
        
        switch(home_cycle_state) {
            case 0: navigate_to(PAGE_PERFORMANCE); break;
            case 1: navigate_to(PAGE_KIT_SELECT); break;
            case 2: navigate_to(PAGE_SEQUENCER); break;
        }
    }
}
```

#### 3. Add Encoder Acceleration
**What**: Detect turn speed and apply multiplier for fast adjustments  
**Why**: Enables rapid tempo changes or pattern editing without losing precision  
**Implementation**:
```c
int apply_acceleration(int raw_delta, uint32_t time_since_last_detent) {
    if (time_since_last_detent < 25000) {  // < 25ms = fast turn
        if (time_since_last_detent < 12500) {  // < 12.5ms = very fast
            return raw_delta * 4;  // x4 multiplier
        }
        return raw_delta * 2;  // x2 multiplier
    }
    return raw_delta;  // Normal speed
}
```

### Medium Priority (Moderate Effort)

#### 4. Add Quick Layer System
**What**: Hold FX/GLO/EDIT buttons to reveal temporary knob/key mappings  
**Why**: Access secondary controls without full page navigation  
**Implementation**:
```c
void update_quick_layer(void) {
    if (button_is_held(FX)) {
        // Override knob assignments to effect parameters
        set_knob_assignment(0, KNOB_REVERB_MIX);
        set_knob_assignment(1, KNOB_DELAY_TIME);
        set_knob_assignment(2, KNOB_COMP_THRESHOLD);
        set_knob_assignment(3, KNOB_FILTER_CUTOFF);
        
        // Show visual indicator
        draw_layer_indicator("FX LAYER ACTIVE");
    } else if (layer_was_active && button_released(FX)) {
        // Restore original assignments
        restore_default_knob_assignments();
        clear_layer_indicator();
    }
}
```

#### 5. Implement OCT+/OCT− Dialog Convention
**What**: Use octave buttons for confirm/cancel in all dialogs  
**Why**: Consistent navigation pattern across entire UI  
**Implementation**:
```c
void handle_dialog_navigation(int dialog_id) {
    if (button_just_pressed(OCT_PLUS)) {
        confirm_dialog(dialog_id);
        navigate_to_previous_page();
    }
    
    if (button_just_pressed(OCT_MINUS)) {
        cancel_dialog(dialog_id);
        navigate_to_previous_page();
    }
}
```

#### 6. Add Idle LED Glow System
**What**: Dim glow on all buttons/keys when idle for panel visibility  
**Why**: Helps users find controls in dark environments (stage use)  
**Implementation**:
```c
void update_idle_leds(void) {
    static uint32_t last_interaction = 0;
    
    if (millis() - last_interaction > 5000) {  // 5 seconds idle
        set_all_leds(LED_DIM_LOW);  // Configurable brightness
    } else {
        set_all_leds(LED_NORMAL);
    }
}

// Reset timer on any button press or knob turn
void on_user_interaction(void) {
    last_interaction = millis();
}
```

### Low Priority (Long-term Enhancements)

#### 7. Add Color Palette System
**What**: Support multiple color schemes (default, high contrast, night mode)  
**Why**: Accessibility and user preference  
**Implementation**: Define palette structure with 5 base colors, derive all UI elements from them.

#### 8. Implement One-Step Undo
**What**: Hold SAVE button to undo last action  
**Why**: Safety net for accidental parameter changes  
**Implementation**: Maintain state history stack, pop on SAVE hold.

#### 9. Add Persistent Help Mode
**What**: Toggle option to keep footer hints always visible  
**Why**: Learning aid for new users  
**Implementation**: Add setting in SETTINGS page, check flag before fading hints.

---

## Comparison Matrix: Felucca vs BR-DRUM

| Feature | Felucca | BR-DRUM Current | Recommendation |
|---------|---------|----------------|----------------|
| **Screen Layout** | Header + 4 Knob Cards + Footer | Dashboard with status indicators | Add knob cards |
| **Button Layers** | Hold for temp map, double-tap to persist | Single-mode buttons only | Implement quick layers |
| **Page Navigation** | Tap cycles through related pages | Dedicated button per page | Add HOME cycling |
| **Visual Feedback** | LED idle glow, footer hints, animations | Footer hints, step indicators | Add LED glow system |
| **Context Sensitivity** | Knobs adapt per page + quick layer override | Knobs adapt per page | Already good; add visual labels |
| **Encoder Mode** | Absolute/Relative + acceleration | Fixed detent steps | Add acceleration |
| **HOME Behavior** | Tap=cycle pages, Hold=menu | Return to PERFORMANCE | Add hold for menu |
| **Dialog Navigation** | OCT+=confirm, OCT−=cancel | Inconsistent | Standardize convention |
| **Help System** | Auto-hints + persistent mode toggle | Auto-hints only | Add persistent option |
| **Color Palettes** | 10 palettes (grayscale, night, etc.) | Single palette | Add palette system |

---

## Implementation Roadmap

### Phase 1: Foundation (Week 1-2)
- [ ] Design knob card layout for each page
- [ ] Implement HOME button cycling logic
- [ ] Add encoder acceleration detection

### Phase 2: Interaction Enhancement (Week 3-4)
- [ ] Build quick layer system architecture
- [ ] Implement hold-button detection
- [ ] Create temporary mapping override system

### Phase 3: Polish (Week 5-6)
- [ ] Add idle LED glow with configurable brightness
- [ ] Standardize OCT+/OCT− dialog navigation
- [ ] Implement one-step undo for SAVE button

### Phase 4: Accessibility (Week 7-8)
- [ ] Design color palette system
- [ ] Add persistent help mode toggle
- [ ] Test with users in various lighting conditions

---

## Technical Constraints & Considerations

### Hardware Limitations
- **Display**: 240×240 pixels, 16-bit color (ST7789)
- **Processor**: JieLi AC791N @ 240 MHz (no FPU)
- **Memory**: Limited RAM for state history (undo system)
- **LED Control**: Must be efficient to avoid audio interference

### Performance Budget
- Audio ISR: 2900µs per 256-sample block
- UI updates must not exceed ~1ms frame time
- Button debouncing: 10-20ms typical
- Encoder sampling: High-frequency polling required for acceleration

### Memory Requirements
- Knob card rendering: ~200 bytes per page
- Quick layer state: ~500 bytes total
- Undo history: ~1KB per action (limit to 10 actions = 10KB)
- Color palettes: ~50 bytes per palette × 10 = 500 bytes

---

## References

### Primary Sources
1. **Felucca Beginner Guide**: https://fuleo.github.io/fm1-guide/felucca.html
2. **Felucca Wiki Features**: https://github.com/hugelton/Felucca/wiki/Features
3. **MvaveFM1-Designer**: https://github.com/Quixotic7/MvaveFM1-Designer
4. **Felucca GitHub**: https://github.com/hugelton/Felucca

### Related Firmware Analysis
- **FREITAKT**: Similar acceleration system (x2 at 20 clicks/sec, x4 at 40)
- **Melodee**: Knob acceleration implementation details
- **FM1VST**: Encoder mode specifications (Absolute/Stepped)

### BR-DRUM Documentation
- Current UI audit: `/home/julesd/Work/BR-Drum/docs/ui_audit_findings.md`
- User manual: `/home/julesd/Work/BR-Drum/docs/user_manual.md`
- Competitive analysis: `/home/julesd/Work/BR-Drum/docs/competitive_analysis.md`

---

## Conclusion

Felucca demonstrates mature UI patterns for hardware-constrained synthesizers. The key innovations—layered button system, knob cards, encoder acceleration, and contextual help—address real usability challenges that BR-DRUM also faces.

**Highest Impact Changes:**
1. **Knob Cards**: Immediate usability improvement with minimal code changes
2. **HOME Cycling**: Reduces navigation friction for common workflows
3. **Encoder Acceleration**: Enables both precision and speed

Implementing these recommendations will bring BR-DRUM's interface closer to Felucca's polish while maintaining the drum-machine-specific workflow optimizations already in place.

---

**Document Status**: Complete  
**Next Review**: After Phase 1 implementation  
**Maintainer**: BR-Drum Development Team