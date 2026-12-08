# BR-DRUM FM-1 Sequencer Visual Guide

## Control Layout

```
┌─────────────────────────────────────────────────────────────┐
│                         FM-1 Hardware                        │
├─────────────────────────────────────────────────────────────┤
│                                                              │
│  [OCT-] [OCT+] [FX] [SEL] [ENV] [LFO] [EDIT] [GLO] [HOME]  │
│   ↓       ↓     ↓     ↓      ↓     ↓     ↓      ↓     ↓    │
│  Octave Effects Select Env  LFO  Edit Global Home          │
│  Shift   Page   Row                                            │
│                                                              │
│  [SAVE] [ARP] [SEQ] [PLAY] [REC]                            │
│    ↓      ↓     ↓     ↓      ↓                               │
│  Save   Arp   Mode  Play  Record                             │
│        Seq    Cycle                                           │
│                                                              │
│  KNOB1 ──→ Grids X Position (in GRIDS mode)                 │
│  KNOB2 ──→ Grids Y Position (in GRIDS mode)                 │
│  KNOB3 ──→ Parameter adjustment                             │
│  KNOB4 ──→ Parameter adjustment                             │
│                                                              │
└─────────────────────────────────────────────────────────────┘
```

## Sequencing Mode Selection

Press **SEQ** to cycle through modes for the selected row:

```
RANDOM → EUCLID → GRIDS → MIDI → TURING → (back to RANDOM)
```

Screen display shows current mode:
```
┌─────────────────┐
│   ROW MODE      │
│                 │
│    EUCLID       │  ← Current mode for selected row
│                 │
└─────────────────┘
```

## Row Selection

Press **SEL** to select which drum row to edit:

```
KICK → SNARE → HH CL → HH OP → CLAP → TOM LO → TOM MD → TOM HI → RIM → COWB
  0      1       2       3       4      5        6        7       8     9
```

Screen display shows selected row:
```
┌─────────────────┐
│  SELECT ROW     │
│                 │
│     SNARE       │  ← Currently selected row
│                 │
└─────────────────┘
```

## Grids XY Map Visualization

In GRIDS mode, the 5x5 map looks like this:

```
Y ↑
127├───┬───┬───┬───┬───┐
   │ N │ N │ N │ N │ N │  N = Pattern Node
   │24 │19 │17 │20 │22 │  (each contains 32-step pattern)
   ├───┼───┼───┼───┼───┤
   │ N │ N │ N │ N │ N │
   │23 │16 │21 │ 1 │ 2 │
   ├───┼───┼───┼───┼───┤
   │ N │ N │ N │ N │ N │
   │18 │14 │ 4 │ 5 │ 3 │
   ├───┼───┼───┼───┼───┤
   │ N │ N │ N │ N │ N │
   │15 │ 7 │13 │12 │ 6 │
   ├───┼───┼───┼───┼───┤
   │ N │ N │ N │ N │ N │
   │10 │ 8 │ 0 │ 9 │11 │
   └───┴───┴───┴───┴───┘→ X
     0   32  64  96 127

KNOB1 controls X (horizontal position)
KNOB2 controls Y (vertical position)

The cursor moves smoothly between nodes using bilinear interpolation.
```

## Pattern Structure

Each pattern node contains 32 steps for 3 parts:

```
Step:  0  1  2  3  4  5  6  7  8  9 ... 31
       │  │  │  │  │  │  │  │  │  │     │
BD:    ●              ●                    ← Kick on beats 1, 3
SD:          ●                    ●        ← Snare on backbeat
HH:  ●  ●  ●  ●  ●  ●  ●  ●  ●  ●  ...   ← Hi-hat on eighth notes

● = trigger (velocity > threshold)
○ = no trigger
```

## Sequencing Modes Explained

### RANDOM Mode
```
Probability: 64/127 (50%)

Step:  0  1  2  3  4  5  6  7  8  9 ...
       ○  ●  ○  ○  ●  ○  ●  ○  ○  ●     ← Random triggers
       
Each step has 50% chance of triggering.
Accents on high random values (>100).
```

### EUCLIDEAN Mode
```
Pulses: 4 across 32 steps

Step:  0  1  2  3  4  5  6  7  8  9 ...
       ●           ○     ●           ○     ← Even distribution
       
Bjorklund algorithm distributes pulses as evenly as possible.
```

### GRIDS Mode
```
XY Position: (64, 64) - center of map

Interpolates between 4 surrounding nodes:
  Node A ──── Node B
    │           │
    │    ●      │  ← Cursor position
    │           │
  Node C ──── Node D

Result = smooth blend of all 4 patterns
```

### MIDI Mode
```
External MIDI input → Direct trigger

MIDI Note On (note 36) → Row 0 (KICK) triggers
MIDI Note On (note 38) → Row 1 (SNARE) triggers
...etc

No internal pattern generation - pure passthrough.
```

### TURING Mode
```
Seed: 0xACE1 (8 bits)

Generation 0: ● ○ ● ○ ● ○ ● ○  ← From seed bits
Generation 1: ● ● ○ ○ ● ● ○ ○  ← Cellular automaton
Generation 2: ● ○ ○ ● ○ ○ ● ●  ← More evolution
Generation 3: ○ ● ● ○ ○ ● ○ ○  ← Final pattern

Mutations add randomness at each generation.
```

## Timing Diagram

All modes share a common clock:

```
BPM: 120 (default)
Step rate: 120 BPM × 8 steps/beat = 960 steps/min = 16 steps/sec

Time:  0ms    62.5ms   125ms   187.5ms  250ms ...
       │      │        │       │        │
Step:  0 ──── 1 ────── 2 ───── 3 ────── 4 ...
       
Each step = 62.5ms at 120 BPM
Pattern length = 32 steps = 2 seconds
```

## Example Configurations

### Classic Rock Beat
```
Row 0 (KICK):  EUCLIDEAN, 4 pulses
Row 1 (SNARE): EUCLIDEAN, 2 pulses  
Row 2 (HH CL): GRIDS, position (32, 96) - steady eighth notes
```

### Ambient Generative
```
Row 0 (KICK):  RANDOM, probability 32 (25%)
Row 1 (SNARE): RANDOM, probability 48 (38%)
Row 2 (HH CL): TURING, seed 0x1234, mutation 64
Row 3 (HH OP): RANDOM, probability 16 (12%)
```

### Live Performance
```
Row 0-9: All MIDI mode
External controller triggers drums directly
No internal sequencing - pure responsiveness
```

## Troubleshooting

**Screen shows wrong mode?**
- Press SEQ to cycle through modes
- Check that SEL is pressed to select the right row first

**No sound in GRIDS mode?**
- Adjust KNOB1/KNOB2 to move XY position
- Some positions may be sparse or silent
- Try center position (64, 64) as starting point

**Pattern too busy/sparse?**
- RANDOM: Adjust probability (lower = sparser)
- EUCLIDEAN: Change pulse count (fewer = sparser)
- TURING: Adjust mutation rate (lower = more stable)

**Timing feels off?**
- Check BPM setting (default 120)
- All modes sync to the same clock
- MIDI mode depends on external tempo