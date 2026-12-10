# SLOOP FM-1 Firmware Reference

**Source:** [isod89/sloop-fm1](https://github.com/isod89/sloop-fm1) (README.md, GUIDE.md, SLOOP.md)  
**Version:** 2.8.5  
**License:** GPL-3.0, based on Felucca by Leo Kuroshita / Hügelton Instruments

---

## Overview

SLOOP is a live groovebox firmware for the M-VAVE FM-1 that transforms it into a four-track instrument: **three synths and a drum machine**. It emphasizes hands-on performance with 16 sounds on white keys, twelve synthesis engines, 153 factory sounds, 37 drum kits, parameter locks, micro timing, fills, and a song mode you play with your hands.

**Key Philosophy:** No factory patterns, nothing to load — everything you hear, you play.

---

## Core Architecture: Track-Based Workflow

### Four-Track System

| Track | Color | Role | Knob Mapping |
|-------|-------|------|--------------|
| **1** | Blue | Synth (shares 8 voices) | KNOB 1 |
| **2** | Green | Synth (shares 8 voices) | KNOB 2 |
| **3** | Yellow | Synth (shares 8 voices) | KNOB 3 |
| **4** | Orange | Drum machine (16 sounds, 6 voices) | KNOB 4 |

**Track Selection:** `ALGORITHM` knob selects the active track on every screen. The entire UI takes the color of the selected track.

### Color Semantics

- **White** = what you're touching
- **Red** = recording
- **Track colors** = persistent identity (blue/green/yellow/orange)
- **Knob colors** match their track's color

---

## UI Layout & Navigation Patterns

### Screen Hierarchy

```
TRACKS (main screen, tap HOME)
├── Visualiser (tap HOME on TRACKS)
├── DRUMS screen (EDIT/SEQ on drum track)
│   ├── Grid page (16 sounds × 16 steps)
│   ├── Kit page (16 pads)
│   └── Sound page (tune/decay per sound)
├── REC READY / FREE TAKE / COUNT-IN (REC while stopped)
├── SONG screen (SAVE on TRACKS, or SAVE + key 16)
├── Pages (tap ENV, LFO, FX, SEL, EDIT, ARP, SEQ, GLO, SAVE)
└── Menu (hold HOME)
    ├── SCREEN (color, zoom, knob accel)
    ├── LIGHTS (button/key backlight)
    ├── AUDIO (lowcut, USB audio/rate, filter reso)
    ├── SEQ (step advance, drum preview)
    └── SYSTEM (2nd core, calibration, MIDI learn clear, about)
```

### The Layer System (Tap vs Hold)

**Every function button has two lives:**

1. **Tap** → opens its pages (sound design, settings)
2. **Hold** → activates a layer (keys and knobs change job)

#### Seven Layers

| Hold | Name | White Keys | KNOB 1-4 | Purpose |
|------|------|------------|----------|---------|
| **FX** | Punch | 27 punch-in effects | FILTER, DUST, DUCK, TRK FILT | Live performance effects |
| **EDIT** | Erase | Erase sound/note | SHIFT, LENGTH ×2/½, TRANSPOSE | Pattern editing |
| **ARP** | Roll | Note repeat | RATE | Rhythmic rolls |
| **SEQ** | Steps | 16 steps of page | SOUND/NOTE, DIV, SWING, LENGTH | Step sequencing |
| **SEL** | Key | Key of song | CHORD, SCALE, KEYS, TRANSPOSE | Harmonic control |
| **GLO** | Mix | Mute/solo/fill/tap | Level 1-4 | Mixing & transport |
| **SAVE** | Song | Play/save sections A-D | — | Song arrangement |

**Layer Lock:** Hold layer button + tap HOME → layer stays open with button released (both hands free). Any other button unlocks it.

**Landmarks:** While a layer is held, keys 1, 5, 9, 13 glow dimly (first key of each row in the 4×4 grid on screen).

---

## Live Recording Workflow

### Three Recording Modes

#### 1. **Free Take** (empty project)
- Press REC → play freely at your own tempo
- Screen shows: *free take*, seconds, and loop it would make (*2 bars · 92 bpm*)
- Press REC on the "1" after your last bar → loop closes, length sets tempo, hits snap to grid
- Takes close by themselves after 24s

#### 2. **Tempo Recording** (project with notes)
- Press REC → arms (*rec ready*, REC light blinks)
- Your first note starts the loop and is step 1
- PLAY also starts it

#### 3. **Overdub** (while playing)
- Press REC while playing → records selected track at once
- Every pass layers on top of the last
- Notes land where you heard them (~12ms latency compensation)
- REC again stops recording; loop plays on

### REC Screen Controls (armed, before first note)

| Knob | Dial | Choices |
|------|------|---------|
| **KNOB 1** | Mode | **free**: tempo follows you · **tempo**: record at set tempo |
| **KNOB 2** | Length | 1, 2 or 4 bars |
| **KNOB 3** | Start | **note**: first note starts loop · **count**: one-bar count-in (4-3-2-1) |
| **KNOB 4** | Quant | **on**: quantize to steps · **off**: keep your timing as nudges |

### What Gets Recorded

- **Synth tracks:** Notes/chords with lengths, ties for held notes, ARP rolls as ratchets, CHORD+ chords as they sound
- **Drum track:** Hits with levels (GHOST, SOFT, NORM, HARD), ARP rolls as ratchets
- **Never recorded:** Punch-in effects, click, notes in layers that use keys for something else

### Advanced Recording Features

**Over held notes (2.7):** On a POLY track, a note recorded while held notes ring no longer cuts them — they go on under it (up to 4 notes at once).

**QUANT off (2.7):** Notes still go into nearest step, but how far off the grid you played becomes that step's **nudge** (SEQ + step + KNOB 4: 1/64 of a step). Pattern plays back with your groove, still editable step by step.

**Hold REC ~2s:** Clear the selected track (ring fills; let go before full = nothing). Undo brings it back.

---

## Effect Routing & Signal Path

### Per-Track Signal Chain

```
Engine → DRIVE (DST) → INSERT (2.6) → SLICER → FILTER (track's own) 
       → Level (and DUCK) → Pan → Sends to chorus/delay/reverb
```

**Drum track:** Has its own INSERT, slicer, filter, level, pan, reverb send, and delay send (2.5).

### Master Signal Chain

```
All tracks + effect returns + TEXTURE bed (2.6)
→ DUST → Punch-in effects → FILT (DJ filter) → MASTER volume → Limiter
```

**Limiter (2.6):** Looks one block (0.7ms) ahead — loud hits already turned down when they come, never pushed into output's soft clipper.

### Master Effects (FX + KNOB 1-3, or GLO → MASTER)

| Effect | Range | Description |
|--------|-------|-------------|
| **DUST** | 0-100% | Old sampler/vinyl: drive into soft clip, lower sample rate (~11kHz), fewer bits (down to 8), low-pass closing to ~3kHz, hiss and crackle while transport plays |
| **DUCK** | 0-100% | Sidechain pump: every kick pumps synth tracks down and back over 1/8 note |
| **FILT** | — | DJ filter: left = low-pass closing, right = high-pass opening, centre = OFF; glides (no zipper noise) |
| **ROLL** | — | Note-repeat rate of ARP + key |

### Punch-In Effects (27 total)

**FX + white key:** Effect runs on whole mix while key held, lets go cleanly when released. Loops and gate locked to tempo, start on grid.

**FX + black key (2.6):** Eleven more effects.

| Key | Effect | Key | Effect |
|-----|--------|-----|--------|
| 1 · F3 | loop 1/4 | 9 · G4 | low-pass sweep |
| 2 · G3 | loop 1/8 | 10 · A4 | high-pass sweep |
| 3 · A3 | loop 1/16 | 11 · B4 | phone |
| 4 · B3 | loop 1/32 | 12 · C5 | bit crush |
| 5 · C4 | stutter (1/16 triplets) | 13 · D5 | alias (sample-rate drop) |
| 6 · D4 | reverse | 14 · E5 | gate 1/16 |
| 7 · E4 | tape stop | 15 · F5 | echo (dotted 1/8) |
| 8 · F4 | half speed | 16 · G5 | tape wobble |

**Black keys (2.6):**
- F#3: KILL LOW (lows gone, <250Hz, 24dB/oct)
- G#3: KILL MID (~250Hz–2.5kHz)
- A#3: KILL HIGH (>2.5kHz)
- C#4: REWIND (record pulled back, slows, stops, spins backwards ~1/3s of past)
- D#4: OCT UP (mix an octave up)
- F#4: FLANGER (jet sweep over a bar)
- G#4: AUTO-PAN (mix in mono, L/R once per beat)
- A#4: FREEZE (mix poured into reverb and held; dies away with SIZE when released)
- C#5: LOOP 8T (loop 1/8 triplet)
- D#5: MONO (L/R in one)
- F#5: FADE OUT (mix fades to nothing over two beats)

**Fade (2.8):** Hold FX, then SELECT → sets fade-in/out for punch-ins, 0 (instant) to 15 (~0.37s).

### Per-Track Effects

- **FILTER** (FX → FILTER, or FX + KNOB 4): One knob, left LP, right HP, centre OFF. Stays when you change sound, can be locked on step, saved with project. Resonance set in HOME menu → AUDIO → FILTER RESO (0-10).
- **Sends** (FX page): DST drive, CHO chorus, DLY delay, REV reverb. Delay/reverb/chorus settings are global (DLY and REV/CHO pages).
- **SLICER** (FX → SLICER): Tempo gate or stutter, 16 patterns, 1/8 to 32T, with depth.
- **INSERT** (FX → INSERT, 2.6): One effect on track alone, right after drive. Types: SOFT, HARD, FOLD, FUZZ, CRUSH, PHASR, FLANG, CHOR. MIX sets dry/wet. A, B, C change with type. Can be locked on step.

### Texture (2.6)

**GLO → TEXTURE:** Looping bed under whole mix (vinyl, tape, rain, wind, radio, room tone, or your sample slot). Goes into dry mix (not sends), before DUST/punch-ins/master filter. Saved with project, one per song section.

| Knob | TEXTURE | TEXTURE 2 |
|------|---------|-----------|
| 1 | **SRC**: OFF, VINYL, TAPE, RAIN, WIND, RADIO, ROOM, USR1-4 | **RATE**: breath duration (1, 2, 4, 8, 16 bars) |
| 2 | **LEVEL** | **WHEN**: PLAY / ALWAYS |
| 3 | **TONE**: left LP, right HP, centre open | **DUCK**: ON (kick pumps it too) |
| 4 | **MOVE**: how much it breathes over RATE | — |

---

## Song Arrangement & Sections

### One Song on the FM-1

The FM-1 holds **one song**: up to **16 steps** of **4 sections, A-D**. Each section holds the four tracks (sounds, patterns, kit, locks, nudges, fill conditions, track filter) and global settings (tempo, swing, key...).

**To keep several songs:** Save an editor Backup file per song and restore the one you want to play.

### Making It Live, by Playing

1. **Make a loop** (the verse). **SAVE + key 5**: *save A*.
2. Change the loop (chorus) and save into **B** (key 6), bridge into **C** (key 7), ending into **D** (key 8).
3. **Play sections live:** SAVE + key 1-4. Playing: section starts on next bar, every track from its first step. Stopped: becomes loop at once.
4. **Quick chain:** Keep SAVE held and tap several section keys (*A B B C*, up to 8, repeats allowed), then let go. First plays on next bar, then each next after previous has played its pattern length, round and round.
5. **Record the song as you play it:** SAVE + key 14. From next bar, every section you play (and how long) is written into song. Again or STOP to end.
6. **Play it back:** SAVE + key 13 switches *loop* / *song*. In song mode PLAY plays whole song and stops at end.

### The SONG Screen

Open with **SAVE tapped on TRACKS** (or on DRUMS), or **SAVE + key 16**.

| Control | Does |
|---------|------|
| KNOB 1 | Song step (cursor) |
| KNOB 2 | That step's section (A-D) |
| KNOB 3 | Its length in bars (1-64) |
| KNOB 4 | Number of steps in song (1-16) |
| REC | Stores current loop into step's section |
| SAVE (tap) | Saves the song |
| OCT− | Loop / song mode |
| OCT+ twice (within 3s) | Loads step's section |
| PLAY | Play / stop |
| HOME | Back to TRACKS |

**Note:** Song settings can only be edited while stopped (*STOP FIRST*). Empty section cannot play (*EMPTY SECTION: REC*).

### SAVE Pages (SAVE tapped, not on TRACKS)

| Page | KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
|------|--------|--------|--------|--------|
| **PRESETS** | Sound (favourites first, then factory by kind, then user presets) | Engine (next/previous) | — | **FAV** (right adds to favourites, left removes) |
| **USER** | **SLOT** 1-32 | **LOAD** (GO) | **ERASE** (GO) | **SAVE** (GO) |
| **SECTION** | **SECT** A-D | **ERASE** (GO, 2.6) | **LOAD** (GO) | **SAVE** (GO) |
| **TOOLS** | **CLRSQ** (clear pattern, GO) | **INIT** (reset sound, GO) | — | **NEW** (new loop, GO) |

**GO values:** One click shows *AGAIN: SAVE* (or LOAD…), second click within ~1.5s does it. Presets/sections written to flash only while song stopped.

---

## Step Sequencer Deep Dive

### Per-Track Capabilities

- **64 steps per track** with own **length** (1-64) and **division** (1/32 to two bars)
- Tracks of different lengths loop on their own and stay in phase (polymeters)
- Synth step: up to 4 notes (chord) with level and ratchet, tie or rest, accent and slide
- Drum step: any of 16 sounds, each with own level and ratchet

### Three Ways to Enter Steps

1. **Live** — REC and play
2. **SEQ layer** — hold SEQ, white keys are steps (all tracks)
3. **NOTES page** (synth tracks, 2.7.2) — tap SEQ: pattern as piano roll

### The NOTES Page (Piano Roll Editor)

| Control | Does |
|---------|------|
| **Keys** | Keys pressed together become step under edit (POLY: up to 4 notes; MONO/LEG/UNI: last one). In chord mode a key writes whole chord. Let go → moves to next step. MIDI keyboard too (2.6). |
| **KNOB 1 NOTE** | Goes from note to note: chord's notes one by one, then next step. TIEs of note are its length, not stops. |
| **KNOB 2 PITCH** | That note's pitch (chord's others stay); empty step gets your last note. |
| **KNOB 3 LEN** | How many steps note lasts: longer turns steps after into TIEs, shorter turns its last TIEs back into RESTs. On POLY track goes on under notes after it (long bass under melody, up to 4 notes/step). Stops at pattern end, same pitch again, or step with ratchets/slide. |
| **KNOB 4 FORCE** | GHOST, SOFT, NORM, HARD, then ACC (accent: step's, for whole chord) |
| **PRESETS** | Zoom: 8, 16, 32 or 64 steps on screen |
| **EDIT (tap)** | Deletes note under edit (chord keeps others; last note takes step and its TIEs) |
| **OCT−/OCT+ (tap)** | Keys' octave |
| **OCT+ held (0.4s)** | Note's **sheet** — strip along bottom: SLIDE, NUDGE, FILL, MOVE, COPY, DELETE. KNOB 1 picks row, KNOB 2 sets it, OCT+ does it, OCT− closes. |

### The DRUMS Grid Sheet (2.7.2)

On grid, **OCT+ held** opens sheet for hit of KNOB 1's sound on KNOB 2's step:
- **RATCHET** (x1-x4)
- **NUDGE** and **FILL** (step's: every sound in it)
- **MOVE** (KNOB 2)
- **COPY** (OCT+: to next step)
- **DELETE** (OCT+)
- OCT− closes

### Nudge (Micro Timing)

**SEQ + step + KNOB 4** moves step off grid, −32 to +31 in 1/64 of a step: minus = early, plus = late. Ratchets move with it; recording and swing stay on grid. On drum track whole step moves, every sound in it. Nudged step shows dot in corner of tile.

### Parameter Locks

A **lock** gives one sound parameter another value **for that step only** (Elektron style).

1. Turn parameter you want on its page (e.g. FX → DLY send, or LFO → RATE). That becomes lock parameter.
2. Hold **SEQ** and hold the step.
3. Turn **PRESETS**: first click makes lock, one click away from track's value; next ones move it. Title line shows it (*lock dst 14*; *lock flt --* = no lock yet).
4. **ALGORITHM** (step still held) steps through other parameters, wrapping round.

At next step without lock on that parameter, comes back to base value. Several locks can sit on one step (one per parameter), **24 per track**. Sound parameters can be locked (and PATTERN page's GATE); arp, key/scale/chord, STRUM/VLEAD, voice-mode, MUTE, LEN/DIV/SWG and global pages cannot (*NOT LOCKABLE*; *NO LOCK LEFT* when 24 used). Locked step shows same dot as nudged one; **SEQ + step + OCT−** clears both.

### Fill Conditions

**SEQ + step + OCT+** cycles step's condition:

| Condition | Mark on tile | Plays |
|-----------|--------------|-------|
| **normal** | — | always |
| **FILL ONLY** | small **F** (top left) | only during fill |
| **NO FILL** | **×** (top left) | always, except during fill |

Call a fill while you play: **GLO + key 9** (as long as you hold it) or **GLO + key 10** (whole next bar). Build beat whose rolls, crashes and pickup notes are FILL ONLY and whose main hat is NO FILL: one finger brings fill in and out on the bar. Skipped step is silent whole (no note, no MIDI, no ratchet, no lock). On drum track condition is step's, every sound in it. STOP ends any fill. Arp and rolls ignore fills.

### Divisions

**DIV**: 1/4, 1/8, **1/16** (default), 1/32, 8T, 16T (triplets), **1/2**, **1BAR**, **2BAR**. A 64-step track at 2BAR lasts 128 bars: drones, chord changes, slow songs.

---

## Drum Track Specifics

### The 16 Sounds

| Key | Sound | Key | Sound | Key | Sound | Key | Sound |
|-----|-------|-----|-------|-----|-------|-----|-------|
| 1 · F3 | KICK | 5 · C4 | HAT | 9 · G4 | SNARE 2 | 13 · D5 | RIDE |
| 2 · G3 | KICK 2 | 6 · D4 | OPEN HAT | 10 · A4 | LOW TOM | 14 · E5 | SHAKER |
| 3 · A3 | SNARE | 7 · E4 | PEDAL HAT | 11 · B4 | HI TOM | 15 · F5 | CONGA |
| 4 · B3 | CLAP | 8 · F4 | RIM | 12 · C5 | CRASH | 16 · G5 | COWBELL |

- **Levels:** GHOST, SOFT, NORM, HARD (hold OCT−/OCT+ while you hit). Softer hits are darker as well as quieter.
- **Ratchets:** Hit can repeat x1-x4 inside its step (ARP rolls record them; SEQ + step + KNOB 3 sets them).
- **Choke:** Closed hat and pedal hat cut open hat.
- **6 drum voices**, separate from synths' 8. When all six sound, a hit takes voice of its own sound if still rings (hi-hat cuts last hi-hat), else oldest voice, kick last: on busy beat kick no longer drops out.

### Kits

**PRESETS** on drum track (or KNOB 1 on DRUMS kit page, or editor) picks kit:

| # | Kits |
|---|------|
| 1-5 | **ACOUSTIC** (sampled studio kit, CC0) and treatments: DEEP, TIGHT, BRIGHT, DUST |
| 6-37 | 32 synthesised kits, 16 sounds each: 808, 909, 606, 80S, VINTAGE, TRAP, DRILL, BOOMBAP, LO-FI, PHONK, HOUSE, D.HOUSE, TECHNO, MINIMAL, ELECTRO, DISCO, GARAGE, JUNGLE, DUBSTEP, DEMBOW, AMAPIANO, AFRO, LATIN, TRIBAL, SYNTHWV, CHIP, ARCADE, GLITCH, INDUSTR, HYPER, AMBIENT, JAZZ |
| 38-41 | **USR1, USR2, USR3, USR4**: your own kit in one sample slot (~7.4s) |
| 42 | **USR3+4**: your own big kit over two slots (~15s) |
| 43-46 | **SYN1, SYN2, SYN3, SYN4** (2.5): your own synthesised kits, made in editor's Drum synth page |

Every kit is level-matched. Kit saved with projects and song sections. Changing kit never touches pattern. Your own kits work like any other: steps, levels, ratchets, fills, choke, MIDI.

### The DRUMS Screen

Open with **EDIT** or **SEQ** tapped on TRACKS screen while drum track selected. Three pages: grid, kit and (2.7) sound; **EDIT/SEQ tapped** goes to next one, **SELECT** right/left walks them.

#### Grid Page

16 sounds × 16 steps, levels as shades, ratchets as notches.

| Control | Does |
|---------|------|
| KNOB 1 **sound** | Picks sound (lane); heard only with MENU → SEQ → **DRUM PREVIEW ON** (OFF by default, quiet for live) |
| KNOB 2 **step** | Moves to step (DRUM PREVIEW ON: you hear what it holds) |
| KNOB 3 **hit** | Right: hit of that sound on that step (NORM) · Left: clear it |
| KNOB 4 **level** | Hit's level up/down (GHOST, SOFT, NORM, HARD) |
| **White keys** | 16 steps of sound picked: press to set step, again to clear it (2.7.1: silent, pattern plays it); keys light that sound's steps |
| **Black keys** (2.7.1) | Pick sound silently: F#3 KICK/KICK 2 · G#3 SNARE/SNARE 2 · A#3 RIM · C#4 CLAP · D#4 HAT/PEDAL · F#4 OPEN HAT · G#4 LOW TOM/HI TOM · A#4 CRASH · C#5 RIDE · D#5 SHAKER/CONGA · F#5 COWBELL (same key again: other sound of its pair); black key of sound picked is lit |
| **OCT−/OCT+** (2.7.1) | Page of steps: 1-16, 17-32, 33-48, 49-64 (round; up to track's length). Up to 2.7: first four black keys |
| **PRESETS** | The kit |
| **SAVE** | SONG screen |
| **HOME** | Back to TRACKS |

#### Kit Page

16 pads that flash on every hit; keys play the pads.

| KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
|--------|--------|--------|--------|
| **kit** | **level** of drum track | **reverb** send of drums | **pan** of drum track |

#### Sound Page (2.7)

Each of 16 sounds tuned and shortened or lengthened, on every kit. Play key (or turn KNOB 1) to pick sound: its pad is framed, and sound you changed shows small square.

| KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
|--------|--------|--------|--------|
| **sound** (you hear it) | **tune**: −8 … +7 semitones | **decay**: −4 (very short) … 0 (as kit has it) … +3 (long) | **level** of drum track |

On synthesised kits (808, 909… and your SYN1-4) DECAY shortens or lengthens sound itself; on sampled kits (ACOUSTIC … DUST, USR) can only shorten it (fade), +3 plays sample as is. **(2.8)** On synthesised kits, TUNE also shapes **brightness** of tone-less sounds (closed hats, shakers, claps), which have no pitch to shift: lower for darker/duller hat, raise for crisper one. Settings kept with project and each section A-D, so section can have own tuning; changing kit keeps them, NEW sets back to 0.

While song plays in song mode, grid's hit and level knobs wait (*STOP THE SONG FIRST*).

---

## Synthesis Engines (Twelve Total)

### Engine List

1. **ANALOG** — Virtual analogue: two oscillators, filter
2. **DIGITAL** — 4-operator FM
3. **PHASE** — Phase distortion (CZ style)
4. **LOFI** — 8-bit chip
5. **SAMPLE** — Sampler
6. **VOICE** — Formant voice (choirs, talkbox)
7. **TRIO** — Three oscillators
8. **WHEEL** — Tonewheel organ
9. **GRAIN** — Granular
10. **FM6** — Six-operator FM, DX7 patches (2.4)
11. **PHYS** — Physical models: strings, bars and bells, drum heads, sympathetic strings (2.5)
12. **NOISE** — Noise, from analogue to digital: colours, crackle, shift registers, metallic tones (2.5)

### Sound Bank

**153 factory sounds**, every one a full patch on one of twelve engines, all level-matched. **PRESETS** browses them **by kind** — basses, keys, organs, pads, leads, plucks and bells, stabs, FX — with kind shown next to name; your **32 user presets** come after.

New project starts at **90 BPM** with *808 BOOM* on track 1, *RHODES* on track 2, *LOFI FLUTE* on track 3 and 808 kit on track 4.

### Polyphony

Three synth tracks **share one pool of 8 voices**; drum track has its own 6. Played on its own, each engine's maximum polyphony:

| Voices | Engines |
|--------|---------|
| **8** | ANALOG, DIGITAL, PHASE, LOFI, SAMPLE, TRIO, WHEEL, NOISE |
| **6** | FM6 |
| **4** | VOICE |
| **3** | GRAIN, PHYS (SYMP model: **2**) |

In **MONO** or **LEGATO** a track plays one note at a time; **UNISON** stacks detuned voices within same cap. When more than one synth track sounds at once, 8-voice pool split between them: part that needs voice takes oldest sounding one.

---

## MIDI & Connectivity

### MIDI In

- **MIDI IN jack** (3.5mm TRS): keyboard or pad controller with MIDI output, through TRS-to-DIN adapter
- **USB**: computer or phone (DAW, MIDI routing app) or USB MIDI host box

Both work at once.

| MIDI Channel | Plays |
|--------------|-------|
| 1, 2, 3 | Synth tracks 1, 2, 3 (2.6: GLO → MIDI → CH1, CH2, CH3 set any channel for each) |
| 10 | Drum track (nearest of its 16 sounds; GLO → MIDI → CH4 changes channel) |
| Others | Selected track: set your keyboard to channel 4 and it follows ALGORITHM (2.6: GLO → MIDI → OTHER = OFF ignores them) |

### MIDI Out

What you play on keys always goes out on USB MIDI, each track on its channel (1-3 synths, 10 drums). **GLO → MIDI 2** (or SYSTEM) → **OUT** = **SEQ** sends what sequencer, arp and rolls play too: every note ended, STOP ends whatever still on, and notes that came in from computer or jack never sent back.

### MIDI Clock In

**GLO → SYSTEM** → **SYNC** = **USB** or **TRS** (INT: SLOOP's own tempo). START plays from top, CONTINUE carries on, STOP stops; tempo follows master and steps follow its 24 pulses a beat, so SLOOP never drifts. When clock stops for half second, PLAY on FM-1 plays at its own tempo again.

**Clock only (2.4):** GLO → MIDI 2 → **IN** = **CLOCK**: SLOOP follows clock and ignores incoming notes (and CCs), handy when DAW or sequencer also sends notes to other gear.

### MIDI CCs (2.5)

Knobs of MIDI controller set sound, on track its channel plays (as notes: 1-3 synths, 10 drums, 4-16 selected track). Standard map of Felucca 1.1.5:

| CC | Sets |
|----|------|
| 5 | GLIDE |
| 7 | LEVEL (on drum channel: GLO → DRUMS → LVL) |
| 10 | PAN |
| 71 | Engine's resonance (RES or Q: ANALOG, TRIO, VOICE, NOISE; others ignore it) |
| 72 · 73 · 75 | Release · Attack · Decay |
| 74 | Track's FILTER: 64 off, lower low-pass, higher high-pass (every engine, drums too) |
| 91 · 93 · 94 | Reverb, chorus and delay sends (on drum channel 91 and 94 are GLO → DRUMS → REV and DLY) |

Other CCs (mod wheel…) ignored. From 2.6 **sustain pedal** (CC 64) and **pitch bend** work too (bend's range: GLO → MIDI 2 → BEND, 1-12 semitones).

**MIDI LEARN (2.6):** Any knob of your controller onto any parameter of a track:
1. **GLO + F#3**: *LEARN: TURN A KNOB*; top line shows **LEARN**.
2. Turn knob of SLOOP you want (any page of track, or LEVEL/PAN on TRACKS): *T1 CUT: SEND A CC*.
3. Move knob on your controller: *CC 21 = T1 CUT*. Go on with other knobs, as many as you like.
4. **GLO + F#3** again: *LEARN DONE*.

A learned CC sets that track's parameter whatever channel it comes on, and no longer does what standard map gave it (up to 16 CCs). Kept through power-off and projects, and in web editor's backups. HOME menu → SYSTEM → **MIDI LEARN CLEAR**, OCT+, forgets it all.

### USB Audio (2.3)

On USB FM-1 is also audio input named **Felucca**: 44.1 or 48 kHz (2.5: phones and apps that only take it), 16-bit stereo, class compliant, no driver. In DAW, Audacity or sampler app on phone choose that input and record: you get master output, exactly what headphones play (after DUST, DUCK and FILT; click and count-in too if they are on). MIDI, editor and installer keep working on same cable.

**HOME menu → AUDIO → USB AUDIO:**
- **MASTER** (default): recording follows MASTER knob, as headphones do. Keep MASTER well up while you record.
- **FULL**: fixed level, as with MASTER all the way up (kept from clipping by limiter); MASTER then only sets headphones. Best for computer input with no level control of its own.

---

## Web Editor Integration

### Layout

Side bar has pages in three groups:
- **Track** (LIVE, Sound, Sequencer, Tracks, Song)
- **Sounds** (Library, Samples, Drum kit, Drum synth)
- **Device** (Projects, Settings)

On top: page title, messages, and on Track pages the **four tracks** (number, sound, engine): click one to select it. With side bar focused, arrow keys move between pages.

### Values

Each value is a tile you **drag up or down like a knob** (Shift: fine), or a bar: click it, then wheel or arrow keys (Shift: steps of 10); **double-click** resets it.

### Key Pages

| Page | What You Do There |
|------|-------------------|
| **LIVE** (2.7) | Whole FM-1 under your hands for a show, from computer, tablet or phone: transport, sections A-D, mixer, punch-in effects as pads, keys/pads, scenes, PERFORM card, chains, roll/erase from keys, pattern tools, pad tune/decay, throws, master volume, MIDI learn, lock, record set as WAV, playlist |
| **Sound** | Every parameter of selected track, as on device: card per button (ENV, LFO, EDIT, VOICE, FX, SEL, ARP), its pages as rows of four coloured values. Engine and Presets pickers, Init sound, Copy to library, Save to file / Load file. On FM6 track, FM6 panel: six operators, Read from track, Send to track, Store in bank (B1-B27), Import SysEx, Store cartridge in bank, Export SysEx. Drum track: DRUMS — kit, level, pan, filter, reverb, delay, INSERT, 16 pads with tune/decay |
| **Sequencer** | Pattern settings (LEN, DIV, SWG, GATE) and steps as device's tiles; step list takes typed note names. On drum track: grid of 16 sounds × steps, with kit: choose level (GHOST, SOFT, NORM, HARD) and roll (x1-x4), then click cell — hit; click again (same level and roll) — cleared; Shift+click — one level louder. Click step for detail: Nudge, Parameter locks, Fill. Reload, Clear sequence. Length: − / + or type 1-64. Grid / Piano roll and Export MIDI / Import MIDI |
| **Tracks** | Four channel strips: level, pan, mute, select; SOLO and REC shown as on device |
| **Song** | Song order of SONG screen: row per section (A-D), its bars (1-64) and how many times in a row; ▲▼ move row, ✕ removes it, Add; At the end: stop or start again. Read from FM-1, Send to FM-1 (16 entries in all; stop song first). Section whose slot is empty marked: save it on FM-1 first |
| **Library** | Your sound library, kept in browser: Save current sound, search by name or tag, filter by engine, sort, Audition, To device slot, Rename, Tags, Duplicate, Delete, Export / Import / Export library; copy factory presets in. Next to it 32 user presets on device: Load, Store current sound, To library, Erase, Export bank. Drag sounds between library and slots |
| **Samples** | Your instruments in USR1-USR4, in three steps, with CHOP |
| **Drum kit** | Your own drum kits, in three steps |
| **Drum synth** | Your own synthesised kits SYN1-SYN4: every value of every sound |
| **Song & sections** | Sections A-D (Load into working loop, Save it into one), Songs (Export this song, Load a song file), Backup (everything on FM-1) |
| **Settings** | GLOBAL (BPM, SWING, CLICK, TUNE), MASTER (DUST, DUCK, FILT, ROLL), DRUMS (CH, LVL, REV, DLY), and system information |
| **Theme** (2.7) | Your own screen colours: five colours, background, accent, track colours, name, with preview. Send to FM-1, Read from FM-1, Remove from FM-1. Share as one line of text |

### Piano Roll and MIDI Files (Sequencer)

**Piano roll** (synth track): steps left to right, notes bottom to top (Octave up/down scroll). Choose note length (1/1 to 1/16 of a bar, in steps of track's DIV), then:
- Click empty spot: note of that length. On first step of chord: one more note of it (4 at most, one length for all, as on device);
- Click note: it goes (last note of chord leaves rests);
- Drag right end of note: shorter or longer (ties), up to next chord.

Every change goes to FM-1 at once, and grid shows same steps.

**Export MIDI** saves selected track's pattern as MIDI file (`sloop-track1.mid`…): notes with their lengths, levels and accents, at song's tempo; drum track as GM drum notes on channel 10.

**Import MIDI** reads MIDI file into selected track, at its DIV. First preview: file's track to take, how many notes and steps, and what changes on way: notes off grid moved to nearest step, more than 4 notes on step (loudest kept), note cut short by next one, notes past step 64. Import replaces track's pattern (and, ticked, sets its length); Cancel leaves it as it was. On drum track, GM notes go to lanes (36 kick, 38 snare, 42 hat…) and velocity to levels, ghost to hard.

Editor writes presets, FM6 bank and backups to flash only while song stopped, as FM-1 does (asks you to stop first). Try without hardware: add `?mock=1` to editor's address. Protocol documented in [web/EDITOR_PROTOCOL.md](https://github.com/isod89/sloop-fm1/blob/main/web/EDITOR_PROTOCOL.md).

---

## Comparison: SLOOP vs BR-DRUM Approach

### SLOOP Philosophy
- **Live performance first:** Everything playable by hand, no factory patterns
- **Layer-based UI:** Tap for pages, hold for layers (keys/knobs change job)
- **Track-centric:** Four tracks with color coding, ALGORITHM selects active track
- **Hands-on song arrangement:** Save/play sections A-D live, quick chains, SONG REC
- **Deep step editing:** Parameter locks, micro timing, fill conditions per step
- **Punch-in effects:** 27 effects on keys while FX held, locked to tempo

### BR-DRUM Current Approach (from README)
- **Button-driven drum machine:** 10 drum rows with independent sequencing modes
- **Algorithmic focus:** RANDOM, EUCLID, GRIDS, MIDI, TURING per row
- **Cross-platform:** FM-1, LV2, Zynthian from shared core
- **Synthesis-first:** Classic drum machine emulation + algorithmic percussion synthesis + sample playback

### Actionable Insights for BR-DRUM

#### 1. **Layer System Could Enhance Button-Driven Workflow**
SLOOP's tap/hold duality is powerful but might be overkill for BR-DRUM's simpler target. However, the concept of **contextual button meanings** could work:
- Short press = primary function (e.g., mute)
- Long press = secondary function (e.g., solo, or open editor page)
- This adds depth without requiring full layer system

#### 2. **Color Coding for Rows/Tracks**
SLOOP's four-color system (blue/green/yellow/orange) provides instant visual feedback. BR-DRUM could:
- Assign colors to drum rows or groups (kick=red, snare=yellow, hats=blue, etc.)
- Use color to indicate active row during editing
- Show color in sequencer grid for quick identification

#### 3. **Live Recording Workflow**
SLOOP's free take + overdub model is excellent for capturing performances. BR-DRUM could adopt:
- **Free recording mode:** Play without tempo, let length set tempo automatically
- **Overdub:** Layer passes on top without erasing previous
- **Latency compensation:** Account for ~12ms key-to-sound delay

#### 4. **Per-Row Parameter Locks**
SLOOP's parameter locks (24 per track) allow per-step variation. BR-DRUM's algorithmic modes could benefit from:
- Per-row locks for density, swing, or probability
- Step-level control over Euclidean rotations or Turing mutations
- Visual indicators (dots in corners) for locked parameters

#### 5. **Song Sections with Live Playback**
SLOOP's A-D sections with quick chains is powerful for live performance. BR-DRUM could:
- Define 4-8 pattern slots as "sections"
- Allow live triggering with next-bar quantization
- Quick chain: tap multiple sections, they play in sequence
- Record song as you play it (which sections, how many bars each)

#### 6. **Punch-In Effects Concept**
SLOOP's 27 punch-in effects on keys while FX held is a performance tool. BR-DRUM could:
- Map effects to buttons/keypad while modifier held
- Examples: filter sweep, bit crush, stutter, reverse, gate
- Keep effects locked to tempo for musical results

#### 7. **Drum Sound Page (Tune/Decay per Sound)**
SLOOP's DRUMS screen has tune and decay per sound on every kit. BR-DRUM already has this in its drum editor (Pitch, Decay, Tone, Level, Pan, Attack), but could:
- Make it accessible from sequencer view without navigating away
- Show visual indicators on grid for sounds with modified parameters

#### 8. **Autosave and Undo/Redo**
SLOOP autosaves every 2.5s when stopped, and has undo/redo. BR-DRUM should:
- Implement automatic project saving
- One-level undo/redo for last edit (recording pass, erase, clear, step edit)
- Hold REC ~2s to clear row (with ring fill animation)

#### 9. **Web Editor Parity**
SLOOP's web editor mirrors device exactly and adds piano roll, MIDI import/export, backup/restore. BR-DRUM could:
- Build web editor that connects via MIDI/SysEx
- Mirror device UI for consistency
- Add features not possible on device (mouse-based editing, bulk operations)

#### 10. **Avoid Over-Engineering**
SLOOP is feature-rich but coherent because every feature serves live performance. BR-DRUM should:
- Focus on drum machine workflow, not try to be a full groovebox
- Keep algorithmic modes as differentiator (RANDOM, EUCLID, GRIDS, TURING)
- Add depth where it enhances rhythm programming, not just for complexity's sake
- Ensure every feature is accessible within 2-3 button presses

---

## Key Takeaways for BR-DRUM Implementation

### High Priority (Core Workflow Enhancements)
1. **Live recording with overdub** — Essential for capturing performances
2. **Undo/redo** — One level, covers last edit
3. **Autosave** — Automatic project preservation
4. **Color coding** — Visual feedback for rows/groups
5. **Per-row parameter access from sequencer** — Quick edits without navigation

### Medium Priority (Performance Features)
6. **Pattern sections with live triggering** — A-D slots, next-bar quantization
7. **Quick chain** — Tap multiple patterns, they play in sequence
8. **Contextual button meanings** — Short/long press for different functions
9. **Punch-in effects** — Modifier + button for temporary effects

### Lower Priority (Advanced Features)
10. **Parameter locks per step** — Per-step variation for algorithmic modes
11. **Micro timing/nudge** — Fine-grained timing adjustment
12. **Fill conditions** — Steps that only play during fills
13. **Web editor** — Desktop companion for detailed editing

### What NOT to Copy from SLOOP
- Full layer system (too complex for drum machine focus)
- Twelve synthesis engines (BR-DRUM is synthesis-first but drum-focused)
- Chord modes and harmonic features (not relevant for drum machine)
- Extensive MIDI implementation (start with basics, expand as needed)

---

## References

- **SLOOP Repository:** https://github.com/isod89/sloop-fm1
- **Documentation:** README.md, GUIDE.md, SLOOP.md
- **License:** GPL-3.0
- **Based on:** Felucca by Leo Kuroshita / Hügelton Instruments
- **Hardware:** M-VAVE FM-1

---

*Document generated: 2026-12-10*  
*For BR-DRUM project research and design reference*