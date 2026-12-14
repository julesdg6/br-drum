# BR-DRUM FM-1 Multi-Mode Sequencer — Visual Reference

## Overview

This document provides visual references for the new multi-mode row sequencer added to BR-DRUM for the M-VAVE FM-1. Each of the 10 drum rows can be independently configured to use one of five sequencing modes.

---

## Hardware Control Layout

```
┌─────────────────────────────────────────────────────────────────┐
│                        M-VAVE FM-1                               │
├─────────────────────────────────────────────────────────────────┤
│                                                                  │
│  Top Row Buttons:                                               │
│  [OCT-] [OCT+] [FX] [SEL] [ENV] [LFO] [EDIT] [GLO] [HOME]     │
│    ↓      ↓     ↓     ↓                                          │
│  Octave Effects Select Row                                      │
│  Shift   Page   Selection                                       │
│                                                                  │
│  Middle Row Buttons:                                            │
│  [SAVE] [ARP] [SEQ] [PLAY] [REC]                               │
│    ↓      ↓     ↓     ↓      ↓                                  │
│  Save   Arp   Mode  Play  Record                                │
│        Seq    Cycle                                              │
│                                                                  │
│  Encoders:                                                      │
│  KNOB1 ──→ Grids X Position (GRIDS mode only)                  │
│  KNOB2 ──→ Grids Y Position (GRIDS mode only)                  │
│  KNOB3 ──→ Parameter adjustment                                │
│  KNOB4 ──→ Parameter adjustment                                │
│                                                                  │
│  Keys (F3-G5): Trigger drums manually                          │
│                                                                  │
└─────────────────────────────────────────────────────────────────┘
```

---

## Sequencing Mode Selection Flow

Press **SEQ** button to cycle through modes for the currently selected row:

```
Current Row: KICK (Row 0)
Press SEQ → 

  RANDOM ──→ EUCLID ──→ GRIDS ──→ MIDI ──→ TURING ──→ (back to RANDOM)
   ↑                                                        │
   └────────────────────────────────────────────────────────┘

Screen Display:
┌──────────────────────┐
│     ROW MODE         │
│                      │
│       EUCLID         │  ← Shows current mode
│                      │
└──────────────────────┘
```

---

## Row Selection

Press **SEL** button to select which drum row to configure:

```
Row Map:
  0: KICK    (Bass Drum)
  1: SNARE   (Snare Drum)
  2: HH CL   (Closed Hi-Hat)
  3: HH OP   (Open Hi-Hat)
  4: CLAP    (Hand Clap)
  5: TOM LO  (Low Tom)
  6: TOM MD  (Mid Tom)
  7: TOM HI  (High Tom)
  8: RIM     (Rimshot)
  9: COWB    (Cowbell)

Press SEL → cycles through rows:
KICK → SNARE → HH CL → HH OP → CLAP → TOM LO → TOM MD → TOM HI → RIM → COWB → (back to KICK)

Screen Display:
┌──────────────────────┐
│    SELECT ROW        │
│                      │
│       SNARE          │  ← Shows selected row
│                      │
└──────────────────────┘
```

---

## Mode-Specific Visualizations

### 1. RANDOM Mode

**Concept:** Stochastic triggering with configurable probability

```
Probability Setting: 64/127 (50%)

Step Timeline (32 steps):
Time →  0    1    2    3    4    5    6    7    8    9   ...
        │    │    │    │    │    │    │    │    │    │
Trig:   ○    ●    ○    ○    ●    ○    ●    ○    ○    ●   ...

Each step has independent 50% chance of triggering.
Accents occur when random value > 100 (high velocity).

Use Case: Generative/ambient patterns, unpredictable rhythms
```

### 2. EUCLIDEAN Mode

**Concept:** Bjorklund algorithm for even pulse distribution

```
Pulses: 4 across 32 steps

Step Timeline:
Time →  0    1    2    3    4    5    6    7    8    9   ...  31
        │    │    │    │    │    │    │    │    │    │         │
Trig:   ●              ○              ●              ○         

Distribution is as even as possible:
- Pulses are spaced uniformly
- No clustering or gaps
- Musically interesting polyrhythms

Use Case: World music patterns, complex but regular rhythms
```

### 3. GRIDS Mode

**Concept:** Mutable Instruments Grids-inspired XY map interpolation

```
5x5 Pattern Map (25 nodes total):

Y ↑
127├─────┬─────┬─────┬─────┬─────┐
   │ N24 │ N19 │ N17 │ N20 │ N22 │  Each node contains:
   ├─────┼─────┼─────┼─────┼─────┤  - 32-step pattern
   │ N23 │ N16 │ N21 │ N1  │ N2  │  - 3 parts (BD/SD/HH)
   ├─────┼─────┼─────┼─────┼─────┤  - Velocity values
   │ N18 │ N14 │ N4  │ N5  │ N3  │
   ├─────┼─────┼─────┼─────┼─────┤
   │ N15 │ N7  │ N13 │ N12 │ N6  │
   ├─────┼─────┼─────┼─────┼─────┤
   │ N10 │ N8  │ N0  │ N9  │ N11 │
   └─────┴─────┴─────┴─────┴─────┘→ X
     0    32    64    96   127

Current Position: ● (cursor at X=64, Y=64)

Interpolation:
The system bilinearly interpolates between the 4 nearest nodes:
  
  N15 ────────── N7
   │              │
   │    ●         │  ← Cursor position
   │              │
  N18 ────────── N14

Result = Smooth morphing between patterns as you turn KNOB1/KNOB2

Control:
- KNOB1 → X position (0-127)
- KNOB2 → Y position (0-127)

Use Case: Live performance, smooth pattern transitions, morphing textures
```

### 4. MIDI Mode

**Concept:** External MIDI input passthrough

```
MIDI Input Flow:

External Controller          FM-1 Row Sequencer
       │                            │
       │ Note On (36)               │
       ├───────────────────────────→│ Row 0 (KICK) triggers
       │                            │
       │ Note On (38)               │
       ├───────────────────────────→│ Row 1 (SNARE) triggers
       │                            │
       │ Note On (42)               │
       ├───────────────────────────→│ Row 2 (HH CL) triggers

No internal pattern generation.
Pure responsive passthrough for live playing.

Use Case: Live performance with external MIDI controller
```

### 5. TURING Mode

**Concept:** Cellular automaton evolution from seed

```
Seed: 0xACE1 (binary: 1010110011100001)

Generation Evolution:

Gen 0 (from seed bits):
Step: ● ○ ● ○ ● ○ ● ○ ● ○ ● ○ ● ○ ● ○ ...
      (repeating seed pattern)

Gen 1 (cellular automaton rule):
Step: ● ● ○ ○ ● ● ○ ○ ● ● ○ ○ ● ● ○ ○ ...
      (neighbors influence each cell)

Gen 2 (more evolution):
Step: ● ○ ○ ● ○ ○ ● ● ○ ○ ● ● ○ ○ ● ● ...
      (complex interactions emerge)

Gen 3 (final pattern):
Step: ○ ● ● ○ ○ ● ○ ○ ● ● ○ ○ ● ● ○ ○ ...
      (used for triggering)

Mutation Rate: 32/127 (~25%)
- At each generation, cells may flip randomly
- Higher mutation = more randomness
- Lower mutation = more deterministic

Use Case: Evolving patterns, organic growth, algorithmic composition
```

---

## Timing Reference

All modes share a common clock synchronized to BPM:

```
Default Tempo: 120 BPM

Step Rate Calculation:
- 120 beats per minute
- 4 steps per beat (sixteenth notes)
- 480 steps per minute
- 8 steps per second

Timing Diagram:
Time (ms):  0     125    250    375     500    625    ...
            │      │      │      │       │      │
Step:       0 ──── 1 ──── 2 ───── 3 ──── 4 ───── 5 ...

Pattern Length: 32 steps = 4 seconds at 120 BPM

Each step generates trigger/accent flags for all 10 rows simultaneously.
```

---

## Example Configurations

### Classic Rock Beat
```
Row 0 (KICK):  EUCLIDEAN mode, 4 pulses
               → Strong, regular kick pattern
               
Row 1 (SNARE): EUCLIDEAN mode, 2 pulses  
               → Backbeat on 2 and 4
               
Row 2 (HH CL): GRIDS mode, position (32, 96)
               → Steady eighth-note hi-hats
               
Result: Solid rock foundation with slight variation
```

### Ambient Generative Texture
```
Row 0 (KICK):  RANDOM mode, probability 32 (25%)
               → Sparse, unpredictable kicks
               
Row 1 (SNARE): RANDOM mode, probability 48 (38%)
               → Medium density snares
               
Row 2 (HH CL): TURING mode, seed 0x1234, mutation 64
               → Evolving hi-hat pattern
               
Row 3 (HH OP): RANDOM mode, probability 16 (12%)
               → Occasional open hats
               
Result: Ethereal, ever-changing ambient rhythm
```

### Live Performance Setup
```
All Rows: MIDI mode
         
External MIDI controller triggers drums directly.
No internal sequencing — pure responsiveness.

Use Case: Playing live with a MIDI pad controller
```

### Polyrhythmic Experiment
```
Row 0 (KICK):  EUCLIDEAN, 5 pulses over 32 steps
Row 1 (SNARE): EUCLIDEAN, 7 pulses over 32 steps
Row 2 (HH CL): EUCLIDEAN, 11 pulses over 32 steps

Result: Complex polyrhythm that gradually shifts phase relationships
```

---

## Troubleshooting Visual Guide

### Problem: Wrong mode showing on screen

```
Check Sequence:
1. Press SEL → Select the row you want to edit
   Screen shows: "SELECT ROW: KICK"
   
2. Press SEQ → Cycle through modes
   Screen shows: "ROW MODE: EUCLID"
   
3. Verify mode changed by pressing SEQ again
   Should cycle: RANDOM → EUCLID → GRIDS → MIDI → TURING
```

### Problem: No sound in GRIDS mode

```
XY Position Check:
- Some positions on the map may be sparse or silent
- Try center position first: X=64, Y=64
- Turn KNOB1 slowly while listening
- Turn KNOB2 slowly while listening
- Look for patterns that trigger regularly

Visual Guide:
┌─────────────────┐
│   XY MAP        │
│                 │
│    ● ← Start here (center)
│                 │
│  Move knobs to explore
└─────────────────┘
```

### Problem: Pattern too busy or sparse

```
Mode-Specific Adjustments:

RANDOM Mode:
- Too busy? → Lower probability (e.g., 32 instead of 64)
- Too sparse? → Raise probability (e.g., 96 instead of 64)

EUCLIDEAN Mode:
- Too busy? → Reduce pulse count (e.g., 3 instead of 5)
- Too sparse? → Increase pulse count (e.g., 7 instead of 4)

TURING Mode:
- Too chaotic? → Lower mutation rate (e.g., 16 instead of 32)
- Too static? → Raise mutation rate (e.g., 64 instead of 32)
- Try different seeds for different patterns
```

### Problem: Timing feels off

```
Checklist:
1. Verify BPM setting (default 120)
2. All internal modes sync to same clock
3. MIDI mode depends on external tempo
4. Check that PLAY button is engaged
5. Try resetting to default BPM if unsure
```

---

## Performance Notes

- **Audio ISR Budget:** 5.8ms per 256-frame block @ 44.1kHz
- **Sequencer Overhead:** Minimal (fixed-point arithmetic only)
- **Memory Usage:** ~2KB for row sequencer state
- **No Dynamic Allocation:** All memory pre-allocated at boot

The multi-mode sequencer adds negligible CPU overhead because:
- Pattern evaluation happens once per step (not per sample)
- All arithmetic is integer-based (no FPU required)
- Bilinear interpolation uses simple shifts and adds
- PRNG is a lightweight LFSR

---

## Future Enhancements

Potential additions for future versions:

1. **Pattern Storage:** Save/load configurations to flash
2. **Chain Mode:** Sequence through multiple patterns automatically
3. **Per-Row BPM:** Different tempo for each row (polyrhythms)
4. **Probability Curves:** Gradual probability changes over time
5. **MIDI Clock Sync:** Follow external MIDI clock precisely
6. **Pattern Morphing:** Smooth transitions between modes
7. **Step Editing:** Direct step programming via encoders
8. **Randomize Button:** Instant random pattern generation

---

## References

- **Mutable Instruments Grids:** https://pichenettes.github.io/mutable-instruments-documentation/modules/grids/
- **Bjorklund Algorithm:** Euclidean rhythm generation
- **Cellular Automata:** Turing machine pattern evolution
- **Dinghy Framework:** https://github.com/zvenson/dinghy
- **BR-DRUM Repository:** https://github.com/julesdg6/br-drum

---

*Document Version: 1.0*  
*Last Updated: December 8, 2025*  
*For BR-DRUM FM-1 Firmware v0.2.0+*