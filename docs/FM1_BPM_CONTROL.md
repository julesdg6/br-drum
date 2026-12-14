# FM-1 BPM Control (Issue #169)

## Overview

The FM-1 drum machine now includes a dedicated BPM (tempo) control accessible from the sequencer page. This allows users to adjust the internal clock tempo directly from the hardware interface.

## Default Tempo

- **Default BPM**: 120
- **Valid Range**: 40-300 BPM
- **Clamping**: Values outside the valid range are automatically clamped to the nearest boundary

## Hardware Control

### Entering/Exiting BPM Edit Mode

Press the **EDIT** button on the sequencer page to toggle BPM edit mode:
- First press: Enter BPM edit mode
- Second press: Exit BPM edit mode

When in BPM edit mode, the display shows a visual indicator that you're adjusting tempo.

### Adjusting BPM

While in BPM edit mode:
- **Knob 3** (rightmost encoder): Adjusts the BPM value
  - Turn clockwise: Increase BPM
  - Turn counter-clockwise: Decrease BPM
  - Each detent changes BPM by 1

The BPM change is applied immediately and affects the sequencer timing.

### Normal Mode Behavior

When **not** in BPM edit mode, Knob 3 adjusts mode-specific parameters for the selected row (e.g., Euclidean pulses, random probability, Turing seed length).

## MIDI/External Clock Sync

The internal BPM control works independently of external MIDI clock:

- **Internal Clock**: When no external MIDI clock is received, the sequencer uses the internal BPM setting
- **External MIDI Clock**: When MIDI clock is detected, it overrides the internal BPM
- **Hybrid Mode**: The internal BPM is still stored and will be used when external clock stops

This allows you to set a preferred internal tempo that's used during standalone operation, while still being able to sync to external sources when needed.

## Implementation Details

### State Management

The sequencer state includes a `bpm_editing` flag:
```c
typedef struct {
    // ... other fields ...
    int bpm_editing;  /* 0 = normal, 1 = editing BPM with knob3 */
} sequencer_state_t;
```

### Input Handling

The input handler checks for BTN_EDIT to toggle BPM edit mode:
```c
if (btn_edges & (1u << BTN_EDIT)) {
    state->bpm_editing = !state->bpm_editing;
}
```

When in BPM edit mode, Knob 3 directly adjusts the row sequencer BPM:
```c
if (sequencer_state.bpm_editing) {
    int new_bpm = row_seq.bpm + e;
    row_seq_set_bpm(&row_seq, new_bpm);  /* Clamps to 40-300 */
}
```

### BPM Setting Function

The `row_seq_set_bpm()` function handles clamping:
```c
void row_seq_set_bpm(row_sequencer_t* seq, int bpm)
{
    if (bpm >= 40 && bpm <= 300) {
        seq->bpm = bpm;
        seq->samples_per_step = (44100 * 60) / (bpm * 8);
    }
}
```

## Testing

Comprehensive tests verify:
- BPM edit mode toggle functionality
- Knob 3 adjusts BPM only when in edit mode
- BPM stays within valid range (40-300)
- Default BPM is 120

Run tests with:
```bash
gcc -I. -Iplatforms/fm1/firmware -Icore/sequencer \
    -o /tmp/test_bpm_control tests/test_fm1_bpm_control.c \
    core/sequencer/row_sequencer.c
/tmp/test_bpm_control
```

## User Experience

### Typical Workflow

1. Navigate to the Sequencer page
2. Press EDIT to enter BPM edit mode
3. Turn Knob 3 to adjust tempo (watch the BPM display update)
4. Press EDIT again to exit BPM edit mode
5. Resume normal sequencer operation with new tempo

### Visual Feedback

The performance page displays the current BPM, allowing users to see the tempo at a glance while playing.

## Related Issues

- Issue #169: Add clear FM-1 BPM control and document default tempo
- Issue #152: Sequencer playback position display (provides context for tempo changes)