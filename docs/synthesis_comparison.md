# Synthesis Quality Comparison: BR-DRUM vs Reference Drum Machines

## Purpose
Document how current BR-DRUM synthesis compares to classic TR-808/909/606 references, identify gaps, and prioritize improvements.

## Methodology
1. Record BR-DRUM output for each drum type across all kit styles
2. Compare against reference recordings (YouTube samples, commercial drum machine demos)
3. Note differences in: envelope shape, frequency content, noise character, decay time
4. Identify top 3 synthesis improvements per drum type

---

## Kick Drum

### BR-DRUM 808 Style
- **Implementation:** Sine sweep 60→45Hz over 100ms, 500ms total decay
- **Characteristics:** Clean sine wave, no saturation, smooth pitch drop
- **File:** `platforms/fm1/firmware/brdrum_fm1.c` → `synth_kick_808()`

### Reference TR-808 Kick
- **Characteristics:** Sine sweep ~55→40Hz, 600ms decay, slight analog saturation/warmth
- **Key Difference:** TR-808 has more "weight" due to saturation and longer tail
- **Improvement Needed:** Add soft clipping stage, extend decay to 600ms

### BR-DRUM 909 Style
- **Implementation:** Higher pitch kick (~70Hz start), shorter decay (~300ms)
- **Characteristics:** Tighter, punchier than 808
- **Reference TR-909:** Even tighter, more click transient at attack

### BR-DRUM 606 Style
- **Implementation:** Generic fallback (not yet kit-specific)
- **Issue:** Should be rawer/simpler than 808/909 per plan Task B3

---

## Snare Drum

### BR-DRUM 909 Style
- **Implementation:** Noise + 180Hz triangle mix, band-pass filtered
- **Characteristics:** Electronic snare character
- **File:** `synth_snare_909()`

### Reference TR-909 Snare
- **Characteristics:** Brighter, more metallic ring, longer decay (~400ms)
- **Key Difference:** 909 has distinctive "ping" from tuned snares
- **Improvement Needed:** Add resonant filter peak at ~300Hz for metallic character

### BR-DRUM 808 Style
- **Implementation:** Generic fallback (noise + triangle, no tuning)
- **Issue:** 808 snare should have characteristic "clap" layer mixed in

---

## Hi-Hat Closed

### Current Implementation
- **Method:** High-passed noise burst, very short decay (~50ms)
- **Characteristics:** Bright, tight
- **File:** `synth_hat()` (shared across all kits)

### Reference TR-808 Closed HH
- **Characteristics:** Metallic "tss" sound, not just filtered noise
- **Key Difference:** Real 808 uses square wave oscillators at specific frequencies (not pure noise)
- **Improvement Needed:** Add metallic resonance using multiple square waves

### Reference TR-909 Closed HH
- **Characteristics:** Even brighter, more "choked" character when accentuated
- **Improvement Needed:** Different decay envelope per kit style

---

## Hi-Hat Open

### Current Implementation
- **Method:** Same as closed but longer decay (~300ms)
- **Issue:** Should have different spectral content than closed (more wash, less attack)

### Reference TR-808 Open HH
- **Characteristics:** Washy, sustained metallic sound with slow decay
- **Key Difference:** Needs different filter characteristics than closed hat

---

## Clap

### Current Implementation
- **Method:** Band-passed noise bursts, medium decay (~200ms)
- **File:** `synth_clap()`

### Reference TR-808 Clap
- **Characteristics:** Multiple layered noise bursts with slight timing offsets
- **Key Difference:** Real clap has 3-4 distinct "slaps" not just one burst
- **Improvement Needed:** Add multiple delayed noise bursts for realistic layering

---

## Tom Drums (Low/Mid/High)

### Current Implementation
- **Method:** Sine with pitch drop, medium decay (~300ms)
- **File:** `synth_tom()` (shared across all kits)

### Reference TR-808 Toms
- **Characteristics:** Distinctive pitched toms with membrane resonance
- **Key Difference:** Each tom should have different base frequency and decay characteristics
- **Improvement Needed:** Kit-specific tuning for each tom position

---

## Rimshot

### Current Implementation
- **Method:** 400Hz square + noise mix, very short (~50ms)
- **File:** `synth_rim()`

### Reference TR-808 Rimshot
- **Characteristics:** Sharp click with metallic character
- **Key Difference:** Needs higher frequency content and sharper transient

---

## Cowbell

### Current Implementation
- **Method:** 540 + 800Hz squares, medium decay (~200ms)
- **File:** `synth_cowbell()`

### Reference TR-808 Cowbell
- **Characteristics:** Distinctive "boing" sound from two square waves
- **Status:** Already closely matches reference ✓

---

## Priority Improvements (Top 5)

Based on impact vs effort:

1. **Kick saturation/warmth** — Add soft clipping to all kick styles (high impact, low effort)
2. **Snare metallic resonance** — Add resonant filter for 909-style ping (medium impact, medium effort)
3. **Hi-hat metallic character** — Replace pure noise with square wave oscillators (high impact, high effort)
4. **Clap layering** — Add multiple delayed bursts for realistic clap (medium impact, low effort)
5. **Tom kit-specific tuning** — Different frequencies per tom position (low impact, low effort)

---

## Next Steps

1. Implement top 3 improvements from priority list
2. Record A/B comparisons after each change
3. Verify objective metrics improve (crest factor, RMS consistency)
4. Subjective listening test with user feedback

---

## References

- TR-808 Demo: https://www.youtube.com/watch?v=98_6sJgZXgE
- TR-909 Demo: https://www.youtube.com/watch?v=K5HlWEYZXNA
- TR-606 Demo: https://www.youtube.com/watch?v=XqZgZfYhBXw
- BR-DRUM Source: `platforms/fm1/firmware/brdrum_fm1.c`