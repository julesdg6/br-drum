# Enhanced multi-layer drum synth

`core/dsp/drum_synth.c` ports the useful part of ORBIT's drum architecture
without changing the existing analogue, TR-909, LinnDrum, or PCM engines.
Each `br_drum_synth_voice_t` is fixed-size and statically owned by its caller,
so triggering and rendering do not allocate memory.

A sound is composed of these layers:

| Parameter group | Purpose |
| --- | --- |
| `wave`, `pitch`, `pitch_bend` | Sine, triangle, square, FM, or bell tone with a pitch drop |
| `partial_semitones`, `partial_level` | A second decaying tone mode |
| `click_level` | Short differentiated-noise attack transient |
| `noise`, `noise_level` | White, metal/cymbal, chip, or clap noise |
| `filter`, `filter_cutoff`, `filter_resonance` | Low-pass, band-pass, or high-pass shaping |
| `noise_high_pass` | Removes low-frequency energy from metallic noise |
| `drive`, `crush_bits`, `crush_hold` | Fixed-point saturation and sample-rate reduction |
| `tone_*`, `noise_*`, `level` | Layer hold, decay, and output gain |

`br_drum_synth_default_kit()` provides a tuned ten-sound demo kit. The shared
engine exposes it through `br_drum_engine_set_synthesis_mode()`:

```c
br_drum_engine_set_synthesis_mode(engine, BR_DRUM_SYNTH_ENHANCED);
```

Legacy mode remains the default, preserving existing behavior and allowing
audible A/B comparisons. The enhanced renderer uses integer phase accumulators,
Q15 arithmetic, fixed-size state, and no floating-point operations in the
audio path.
