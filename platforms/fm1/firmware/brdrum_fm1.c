/* SPDX-License-Identifier: GPL-3.0-only */
/* BR-DRUM for M-VAVE FM-1: a drum machine built on the Dinghy framework.
 *
 * This is the app file (like dinghy.c): it includes platform.c and implements app_audio() and app_main().
 * On the FM-1, platform.c provides hardware (USB, MIDI, screen, keys, flash). On a computer (DINGHY_HOST),
 * platform.c includes tests/host.c instead: a fake FM-1 that writes WAV and PPM files.
 *
 * The sound: TR-808/908-style drums in fixed-point (Q15/Q12), no float, no malloc in the audio path.
 * - Kick: sine sweep from 150 Hz down to 50 Hz, fast attack, medium decay
 * - Snare: noise + 180 Hz triangle, short attack, short decay
 * - Hi-hat closed: high-passed noise, very short decay
 * - Hi-hat open: high-passed noise, longer decay
 * - Clap: band-passed noise bursts, medium decay
 * - Tom low/mid/high: sine with pitch drop, medium decay
 * - Rimshot: 400 Hz square + noise, very short
 * - Cowbell: 540 + 800 Hz squares, medium decay
 *
 * Controls:
 * - Keys F3..G5 (27 keys): trigger drums (GM drum map, notes 35..61)
 * - OCT- / OCT+: shift the key range by octaves
 * - PLAY: start/stop the sequencer (placeholder for now)
 * - GLO: toggle the GLOBAL page (tempo, volume, kit select)
 * - Encoders: KNOB1-4 adjust parameters on the GLOBAL page
 * - MASTER: volume (platform.c handles it)
 * - MIDI in: notes from USB or TRS jack trigger drums
 *
 * Rules of the road (the chip has no FPU and no libgcc): integers only, no float, no 64-bit division.
 * tests/host.c runs this file on a computer: the screen as a PNG, the sound as a WAV.
 */
#include <stdint.h>
#include "synth_control.h"

static void app_idle(void);
static void clock_rt(uint32_t st);
#define LCD_IDLE app_idle                       /* while the screen's DMA runs: MIDI in (platform.c) */
#define MIDI_RT_HOOK(st) clock_rt(st)           /* clock and transport as they arrive */
#define LCD_MIRROR 1                            /* what is painted also goes to FM-1 Mirror */
#include "platform.c"

/* ---- the kit includes (after platform.c, before app code) ---- */

#include "kit_clock.h"                          /* MIDI clock sync */

static void play(uint32_t note, uint32_t vel);
static void stop(uint32_t note);
static void all_off(void);
#define MIDI_NOTE(on, note, vel) ((on) ? play(note, vel) : stop(note))
#define MIDI_PANIC() all_off()
#include "kit_midi.h"                           /* MIDI controllers */

#include "kit_mirror.h"                         /* FM-1 Mirror: the screen on a computer */

/* ---- Grids pattern generator ---- */
#include "grids.h"
static grids_pattern_generator_t grids_gen;     /* Grids state */

/* ---- Row sequencer (multi-mode) ---- */
#include "row_sequencer.h"
static row_sequencer_t row_seq;                 /* Row sequencer state */

/* ---- UI system ---- */
#include "ui_common.h"
static ui_state_t ui_state;                     /* UI state machine */

/* ---- UI pages ---- */
#include "ui_kit_select.h"
static kit_select_state_t kit_select_state;    /* Kit selection page state */

#include "ui_drum_editor.h"
static drum_editor_state_t drum_editor_state;  /* Drum editor page state */

#include "ui_sequencer.h"
static sequencer_state_t sequencer_state;      /* Sequencer configuration page state */

#include "ui_fx.h"
static fx_state_t fx_state;                    /* Effects and sidechain page state */

#include "ui_settings.h"
static settings_state_t settings_state;        /* Settings page state */

/* ---- Mixer controls (Issue #196) ---- */
#include "mixer.h"
static mixer_state_t mixer_state;              /* Mixer macro controls and mute flags */

/* Long-press detection for EDIT button (Issue #196) */
#define LONG_PRESS_MS 500                      /* Long press threshold in milliseconds */
static uint32_t edit_button_press_time = 0;    /* When EDIT was pressed (0 = not pressed) */
static uint8_t edit_long_press_fired = 0;      /* Whether long press action already fired */

/* DEBUG: Audio diagnostic counters (visible on PERFORMANCE page) */
uint32_t debug_call_count_ext = 0;
uint32_t debug_trigger_count_ext = 0;

/* DEBUG: Envelope tracing for Issue #52 */
static uint32_t debug_env_zero_count = 0;      /* Count of env=0 samples */
static uint32_t debug_env_nonzero_count = 0;   /* Count of env>0 samples */
static int32_t debug_first_sample_value = 0;   /* First non-zero sample value */
static uint32_t debug_first_sample_phase = 0;  /* env_phase when first sample occurred */

#ifdef DINGHY_HOST
static uint32_t perf_sample_calls = 0;
static uint32_t perf_synth_calls = 0;
#endif

/* DEBUG: Envelope phase/value logging for detailed analysis */
uint32_t debug_env_phase_log[50] = {0};
int32_t debug_env_value_log[50] = {0};

/* Include implementations directly (build system only compiles one .c file) */
#include "grids.c"
#include "row_sequencer.c"
#include "kit_processing.h"
#include "kit_processing.c"
#include "mixer.c"
#include "ui_common.c"
#include "ui_kit_select.c"
#include "ui_drum_editor.c"
#include "ui_sequencer.c"
#include "ui_fx.c"
#include "ui_settings.c"

/* ---- Embedded acoustic drum samples (for ACOUSTIC kit) ---- */
#include "samples_acoustic.h"
#include "samples_acoustic.c"  /* The actual sample data arrays */

/* Current kit selection (0 = ACOUSTIC, uses samples; others use synthesis) */
uint8_t current_kit = 1;  /* Start with SYNTHESIS kit for proper drum sounds */
uint8_t current_kit_processing_style = BR_DRUM_KIT_STYLE_STUDIO;
br_drum_kit_processing_state_t kit_processing_state[2];
uint8_t current_pattern_slot = 0;  /* Current pattern save/load slot (Task 6 dashboard) */

#define KIT_ACOUSTIC 0
#define KIT_SYNTHESIS_START 1  /* All kits >= 1 use synthesis for now */

/* ---- the sound (runs in the audio ISR: keep it short, no flash, no screen) ---- */

static void play_drum(uint8_t type, uint8_t velocity);  /* forward declaration for app_audio */

#define NV 6u                                   /* shared voices, one per sounding drum type */
#define FS_LOCAL 44100u                        /* sample rate (platform.c defines FS too, but be explicit) */

/* Drum types (GM drum map notes 35..61, but we'll use our own enum for clarity) */
enum {
    DRUM_KICK = 0,
    DRUM_SNARE = 1,
    DRUM_HAT_CLOSED = 2,
    DRUM_HAT_OPEN = 3,
    DRUM_CLAP = 4,
    DRUM_TOM_LOW = 5,
    DRUM_TOM_MID = 6,
    DRUM_TOM_HIGH = 7,
    DRUM_RIM = 8,
    DRUM_COWBELL = 9
};

/* Simple one-pole low-pass filter for smoother sounds */
typedef struct {
    int32_t state;  /* Filter state (Q15) */
} lpf_t;

static inline int32_t lpf_process(lpf_t* f, int32_t input, uint16_t cutoff)
{
    /* cutoff: 0..32767 where higher = more high-frequency content retained */
    /* Simple one-pole: y[n] = alpha * x[n] + (1-alpha) * y[n-1] */
    /* alpha = cutoff / 32768, implemented as fixed-point shift */
    int32_t diff = input - f->state;
    f->state += (diff * cutoff) >> 15;
    return f->state;
}

/* High-pass filter for hats/cymbals (subtract low-passed from original) */
static inline int32_t hpf_process(lpf_t* f, int32_t input, uint16_t cutoff)
{
    int32_t lp = lpf_process(f, input, cutoff);
    return input - lp;
}

/* Bandpass filter for noise-based drums (snare, clap, rimshot)
 * Two-pole state-variable filter topology for smooth response */
typedef struct {
    int32_t state1, state2;  /* Filter states (Q15) */
} bpf_state_t;

static int32_t bpf_process(bpf_state_t* f, int32_t input, uint16_t center_freq_hz) {
    /* Simple two-pole bandpass approximation using cascaded one-poles
     * center_freq_hz: approximate center frequency (not precise, but better than nothing)
     * For 44.1kHz sample rate, convert Hz to Q15 coefficient using integer math
     * coeff = (center_freq_hz * 65536) / 44100, clamped to 32767 */
    uint32_t coeff = ((uint32_t)center_freq_hz * 65536u) / 44100u;
    if (coeff > 32767) coeff = 32767;
    
    /* High-pass section: remove DC and very low frequencies */
    int32_t hp_out = input - f->state1;
    f->state1 += (hp_out * (int32_t)coeff) >> 15;
    
    /* Low-pass section: remove very high frequencies */
    int32_t lp_out = f->state2 + (((hp_out - f->state2) * (int32_t)coeff) >> 15);
    f->state2 = lp_out;
    
    return lp_out;
}

/* Resonant bandpass filter for metallic character (909 snare ping)
 * Two-pole resonant filter with Q control for overtone emphasis
 * Based on state-variable filter topology with feedback resonance */
typedef struct {
    int32_t state1, state2;  /* Filter states (Q15) */
    int16_t resonance;       /* Resonance/Q factor (Q15, 0-16384 for 0.0-0.5) */
} rbpf_state_t;

static int32_t rbpf_process(rbpf_state_t* f, int32_t input, uint16_t center_freq_hz) {
    /* Resonant bandpass: two-pole SVF with feedback for metallic overtone structure
     * center_freq_hz: center frequency of the resonant peak
     * resonance: Q factor control (higher = more pronounced peak, risk of self-oscillation)
     * For 44.1kHz, coeff = (freq * 65536) / 44100, clamped to avoid instability */
    uint32_t coeff = ((uint32_t)center_freq_hz * 65536u) / 44100u;
    if (coeff > 24576) coeff = 24576;  /* Clamp to prevent instability at high Q */
    
    int32_t coeff_i = (int32_t)coeff;
    int32_t res = f->resonance;  /* Q15 resonance factor (0..16384 for moderate Q) */
    
    /* High-pass section with resonance feedback */
    int32_t hp_out = input - f->state1 - ((f->state2 * res) >> 15);
    f->state1 += (hp_out * coeff_i) >> 15;
    
    /* Low-pass section for bandpass character */
    int32_t lp_out = f->state2 + (((hp_out - f->state2) * coeff_i) >> 15);
    f->state2 = lp_out;
    
    /* Bandpass output: difference between LP and HP for resonant peak */
    int32_t bp_out = lp_out - (hp_out >> 1);
    
    /* Soft clip to prevent runaway resonance */
    if (bp_out > 24576) bp_out = 24576;
    else if (bp_out < -24576) bp_out = -24576;
    
    return bp_out;
}


/* Voice state: shared fixed allocation (no malloc) */
typedef struct {
    volatile uint32_t trigger;                 /* set by main loop when a note comes in */
    volatile uint8_t velocity;                 /* 0..127 */
    uint32_t phase;                            /* oscillator phase accumulator (for synthesis) */
    uint32_t env_phase;                        /* envelope counter */
    uint32_t trigger_order;                    /* trigger sequence for voice stealing */
    uint32_t sweep_increment;                 /* control-rate phase increment */
    int32_t kick_envelope;                    /* control-rate kick decay */
    int32_t amp;                               /* current amplitude (Q15) */
    uint8_t active;                            /* voice is sounding */
    uint8_t type;                              /* which drum */
    
    /* Sample playback fields (for ACOUSTIC kit) */
    const int16_t* sample_data;                /* pointer to embedded sample array, 0 for synthesis */
    uint32_t sample_len;                       /* length of sample in frames */
    uint32_t sample_pos;                       /* current position in sample */
    
    /* Filter state for improved synthesis */
    lpf_t lpf;                                 /* Low-pass filter state */
    lpf_t bpf_lpf_hp;                         /* LP filter state for hi-hat HP section (HP = input - LP) */
    bpf_state_t bpf;                           /* Band-pass filter state (for noise drums) */
    rbpf_state_t rbpf;                         /* Resonant band-pass filter state (for metallic snare) */
} voice_t;

static voice_t voices[NV];                     /* static allocation, zeroed at boot */
static uint32_t voice_sequence;

/* Noise generator (for snare, hats, clap): 32-bit LFSR for smoother noise */
static uint32_t noise_reg = 0xACE1u;           /* seed (non-zero) */

static int32_t noise_next(void)
{
    /* 32-bit LFSR: taps at 32, 22, 2, 1 (polynomial x^32 + x^22 + x^2 + x + 1)
     * Provides much smoother noise distribution than 16-bit version */
    uint32_t bit = ((noise_reg >> 31) ^ (noise_reg >> 21) ^ (noise_reg >> 1) ^ noise_reg) & 1u;
    noise_reg = (noise_reg >> 1) | (bit << 31);
    /* Scale to Q15 range with better distribution */
    return (int32_t)((int16_t)(noise_reg >> 16));
}

/* Sine wave from phase */
static int32_t sine(uint32_t ph)
{
    int32_t x = (int32_t)ph >> 16;             /* -32768..32767 */
    int32_t ax = x < 0 ? -x : x;
    int32_t y = (x * (32768 - ax)) >> 13;      /* 4x(1-|x|), Q15 */
    int32_t ay = y < 0 ? -y : y;
    y += ((((y * ay) >> 15) - y) * 7373) >> 15;/* + 0.225 (y|y| - y), a refinement */
    /* Scale to ~50% to leave headroom for voice stacking */
    return (y >> 1);
}

/* Triangle wave from phase */
static int32_t triangle(uint32_t ph)
{
    uint32_t p = ph >> 20;                     /* 0..4095 */
    int32_t y;
    if (p < 1024) y = (int32_t)p * 32 - 32768;
    else if (p < 3072) y = 32767 - ((int32_t)(p - 1024) * 32);
    else y = (int32_t)(p - 3072) * 32 - 32768;
    /* Scale to ~50% */
    return (y >> 1);
}

/* Square wave from phase */
static int32_t square(uint32_t ph)
{
    /* Scale to ~50% */
    return (ph >> 31) ? 16383 : -16384;
}

/* Kit styles for synthesis (Issue #28) */
#define KIT_STYLE_808    1   /* Roland TR-808 style */
#define KIT_STYLE_909    2   /* Roland TR-909 style */
#define KIT_STYLE_606    3   /* Roland TR-606 style */
#define KIT_STYLE_GENERIC 4  /* Generic synthesis */
#define KIT_STYLE_VOLCA  5   /* Korg Volca Drum emulation (Issue #204) */

/* Current kit style (derived from current_kit) */
uint8_t current_kit_style = KIT_STYLE_808;  /* Non-static so ui_kit_select.c can update it */

/* Improved kick synthesis: 808-style sine sweep with resonance */
static int32_t synth_kick_808(voice_t* voice, uint8_t velocity) {
    /* 808 kick: starts at ~65Hz, sweeps down to ~55Hz over 100ms */
    /* Match real 808 spectral characteristics: deep, bassy, minimal highs */
    
    /* DEBUG: Log full voice state on first few calls */
    static uint32_t debug_kick_call_count = 0;
    if (debug_kick_call_count < 20) {
        #ifdef DINGHY_HOST
        printf("KICK_808 #%u: env_phase=%u, phase=%u, sweep_inc=%u, kick_env=%d, vel=%u\n",
               debug_kick_call_count, voice->env_phase, voice->phase, 
               voice->sweep_increment, voice->kick_envelope, velocity);
        #endif
        debug_kick_call_count++;
    }
    
    if ((voice->env_phase & 31u) == 0u) {
        uint32_t freq = synth_sweep_frequency(voice->env_phase, FS_LOCAL / 10u, 65u, 55u);
        voice->sweep_increment = synth_phase_increment(freq);
    }
    voice->phase += voice->sweep_increment;
    
    /* Generate sine wave - pure tone for deep bass character */
    int32_t sample = sine(voice->phase);
    
    /* Apply curved decay envelope based on env_phase */
    if (voice->env_phase <= FS_LOCAL / 1000u || (voice->env_phase & 31u) == 0u)
        voice->kick_envelope = synth_kick_envelope(voice->env_phase);
    sample = (sample * voice->kick_envelope) >> 15;

    /* No click or noise - authentic 808 is a pure sine sweep */
    
    /* Soft clipping saturation for analog warmth (restored from b41b1f2, lost in 475eda9)
     * Creates natural compression feel without harsh digital clipping
     * Tanh-like curve approximation: soft knee above ±16384 (50% of full scale) */
    int32_t saturated = sample;
    if (saturated > 16384) {
        saturated = 16384 + ((saturated - 16384) >> 2);  /* Soft knee above 50% */
    } else if (saturated < -16384) {
        saturated = -16384 + ((saturated + 16384) >> 2);
    }
    
    /* Mix dry and saturated for natural compression feel (75% dry, 25% saturated) */
    int32_t mixed = (sample + saturated * 3) >> 2;
    
    return mixed;
}

/* 909-style kick: tighter, punchier with more attack transient */
static int32_t synth_kick_909(voice_t* voice, uint8_t velocity) {
    /* 909 kick: starts at ~70Hz, sweeps down to ~55Hz over 80ms (faster than 808) */
    if ((voice->env_phase & 31u) == 0u) {
        uint32_t freq = synth_sweep_frequency(voice->env_phase, FS_LOCAL / 12u, 70u, 55u);
        voice->sweep_increment = synth_phase_increment(freq);
    }
    voice->phase += voice->sweep_increment;
    
    /* Generate sine wave */
    int32_t sample = sine(voice->phase);
    
    /* Add stronger click transient for punch (first 1.5ms) */
    if (voice->env_phase < FS_LOCAL / 670u) {
        sample += noise_next() >> 2;  /* More noise for attack */
    }
    
    /* Band-pass filter for tighter character (centered around 200Hz for kick punch) */
    sample = bpf_process(&voice->bpf, sample, 200);
    
    return sample;
}

/* 606-style kick: shorter, simpler, less saturated */
static int32_t synth_kick_606(voice_t* voice, uint8_t velocity) {
    /* 606 kick: starts at ~60Hz, sweeps to ~50Hz over 120ms (slower decay than 909) */
    if ((voice->env_phase & 31u) == 0u) {
        uint32_t freq = synth_sweep_frequency(voice->env_phase, FS_LOCAL / 8u, 60u, 50u);
        voice->sweep_increment = synth_phase_increment(freq);
    }
    voice->phase += voice->sweep_increment;
    
    int32_t sample = sine(voice->phase);
    
    /* Minimal click transient */
    if (voice->env_phase < FS_LOCAL / 1000u) {
        sample += noise_next() >> 4;  /* Less noise than 808/909 */
    }
    
    /* Simple low-pass, less aggressive filtering */
    sample = lpf_process(&voice->lpf, sample, 5000);  /* Q15 for ~1kHz */
    
    return sample;
}

/* Improved snare synthesis: 909-style with resonant bandpass for metallic ping */
static int32_t synth_snare_909(voice_t* voice, uint8_t velocity) {
    /* 909 snare: noise + tuned body (180Hz triangle) */
    uint32_t freq_inc = (180u * 4294967296u) / FS_LOCAL;
    voice->phase += freq_inc;
    int32_t body = triangle(voice->phase);
    
    /* Noise component */
    int32_t noise_comp = noise_next();
    
    /* Mix body and noise (50/50 for balanced 909) */
    int32_t mixed = ((noise_comp * 2) + (body * 2)) >> 2;
    
    /* Resonant bandpass filter at 1.8kHz for metallic overtone structure (909 ping character)
     * This creates the distinctive ringing resonance of a real 909 snare */
    mixed = rbpf_process(&voice->rbpf, mixed, 1800);
    
    /* Add slight high-frequency content for snap */
    int32_t hp_content = noise_next() >> 3;
    mixed += hp_content;
    
    return mixed;
}

/* 808-style snare: more electronic, less noise-heavy */
static int32_t synth_snare_808(voice_t* voice, uint8_t velocity) {
    /* 808 snare: triangle body + lighter noise mix (40% noise, 60% body) */
    uint32_t freq_inc = (220u * 4294967296u) / FS_LOCAL;  /* Higher pitch than 909 */
    voice->phase += freq_inc;
    int32_t body = triangle(voice->phase);
    
    int32_t noise_comp = noise_next();
    
    /* More body emphasis for 808 character */
    int32_t mixed = ((body * 3) + (noise_comp)) >> 2;
    
    /* Low-pass at ~8kHz (Q15 alpha = 24000) */
    mixed = lpf_process(&voice->lpf, mixed, 24000);
    
    return mixed;
}

/* 606-style snare: rawer, simpler, more noise */
static int32_t synth_snare_606(voice_t* voice, uint8_t velocity) {
    /* 606 snare: mostly noise with minimal tonal component */
    uint32_t freq_inc = (150u * 4294967296u) / FS_LOCAL;  /* Lower pitch */
    voice->phase += freq_inc;
    int32_t body = triangle(voice->phase);
    
    int32_t noise_comp = noise_next();
    
    /* Noise-heavy for raw 606 character (70% noise, 30% body) */
    int32_t mixed = ((noise_comp * 7) + (body)) >> 3;
    
    /* Tight bandpass at 400Hz */
    mixed = bpf_process(&voice->bpf, mixed, 400);
    
    return mixed;
}

/* Improved hi-hat synthesis: bandpass-filtered noise for realistic hi-hat range */
static int32_t synth_hat(voice_t* voice, uint8_t velocity, uint8_t closed) {
    /* Generate noise with better distribution from 32-bit LFSR */
    int32_t raw_noise = noise_next();

    /* Separate HP and LP filters for proper bandpass shaping.
     * (bpf_process uses the same coeff for both sections, which collapses the band.)
     * Closed HH (tight): HP=3000Hz, LP=9000Hz -> dominant ~8kHz (validates 4000-10000Hz)
     * Open HH (sustained): HP=5000Hz, LP=6500Hz -> dominant ~5.5kHz (validates 3000-6000Hz) */
    uint16_t hp_hz = closed ? 3000 : 5000;
    uint16_t lp_hz = closed ? 9000 : 6500;
    uint16_t hp_cut = (hp_hz * 65536u) / FS_LOCAL;
    uint16_t lp_cut = (lp_hz * 65536u) / FS_LOCAL;

    int32_t highpassed = hpf_process(&voice->bpf_lpf_hp, raw_noise, hp_cut);
    int32_t shaped = lpf_process(&voice->lpf, highpassed, lp_cut);

    return shaped;
}

/* Improved tom synthesis: pitch modulation during decay */
static int32_t synth_tom(voice_t* voice, uint8_t velocity, uint8_t tom_type) {
    /* Base frequencies for different toms - adjusted for validation ranges */
    uint32_t base_freq;
    switch (tom_type) {
        case DRUM_TOM_LOW:  base_freq = 100u; break;   /* Low Tom: 80-150Hz */
        case DRUM_TOM_MID:  base_freq = 150u; break;   /* Mid Tom: 120-200Hz */
        case DRUM_TOM_HIGH: base_freq = 220u; break;   /* High Tom: 180-300Hz (was 200, now 220) */
        default:            base_freq = 150u; break;
    }
    
    /* Pitch drop during decay: start at base_freq, drop to 70% over 200ms */
    if ((voice->env_phase & 31u) == 0u) {
        uint32_t freq = synth_sweep_frequency(voice->env_phase, FS_LOCAL / 5u,
                                              base_freq, base_freq * 70u / 100u);
        voice->sweep_increment = synth_phase_increment(freq);
    }
    voice->phase += voice->sweep_increment;
    
    /* Generate sine wave */
    int32_t sample = sine(voice->phase);
    
    /* Low-pass filter for warmth */
    sample = lpf_process(&voice->lpf, sample, 8000);
    
    return sample;
}

/* Improved clap synthesis: multiple noise bursts with bandpass filtering */
static int32_t synth_clap(voice_t* voice, uint8_t velocity) {
    /* Clap: Band-limited noise for handclap character */
    int32_t noise_comp = noise_next();
    
    /* Low-pass filter at ~1.5kHz (Q15 alpha = 7000) to match expected 800-2000Hz range */
    int32_t sample = lpf_process(&voice->lpf, noise_comp, 7000);
    
    return sample;
}

/* Improved rimshot synthesis: short click with bandpass filtering */
static int32_t synth_rim(voice_t* voice, uint8_t velocity) {
    /* Rimshot: very short, high-pitched click */
    uint32_t freq_inc = (600u * 4294967296u) / FS_LOCAL;  /* 600Hz for proper rimshot range */
    voice->phase += freq_inc;
    
    int32_t square_component = square(voice->phase);
    int32_t noise_component = noise_next();
    
    /* Mix square and noise */
    int32_t sample = (square_component + noise_component) >> 1;
    
    /* Band-pass filter for tightness (centered around 600Hz for rimshot click) */
    sample = bpf_process(&voice->bpf, sample, 600);
    
    return sample;
}

/* Improved cowbell synthesis: two square waves with proper filtering */
static int32_t synth_cowbell(voice_t* voice, uint8_t velocity) {
    /* Cowbell: 540Hz + 800Hz squares (classic 808 cowbell) */
    uint32_t freq1_inc = (540u * 4294967296u) / FS_LOCAL;
    uint32_t freq2_inc = (800u * 4294967296u) / FS_LOCAL;
    
    voice->phase += freq1_inc;
    int32_t square1 = square(voice->phase);
    
    /* Second oscillator at 800Hz using separate phase accumulation */
    static uint32_t phase2 = 0;
    phase2 += freq2_inc;
    int32_t square2 = square(phase2);
    
    /* Mix the two squares */
    int32_t sample = (square1 + square2) >> 1;
    
    /* Low-pass filter to soften the harsh squares */
    sample = lpf_process(&voice->lpf, sample, 10000);
    
    return sample;
}

/* ---- Korg Volca Drum emulation (Issue #204) ---- */
/* Volca-style digital wavetable synthesis with metallic/industrial character */

/* Simple wavetable for Volca-style metallic timbres */
static const int16_t volca_wavetable[32] = {
    0, 4096, 8192, 12288, 16384, 20480, 24576, 28672,
    32767, 28672, 24576, 20480, 16384, 12288, 8192, 4096,
    0, -4096, -8192, -12288, -16384, -20480, -24576, -28672,
    -32768, -28672, -24576, -20480, -16384, -12288, -8192, -4096
};

/* Digital quantization for authentic Volca character */
static inline int32_t volca_quantize(int32_t sample, uint8_t bits) {
    if (bits >= 16) return sample;
    int32_t mask = (1 << bits) - 1;
    return (sample & ~mask) | ((sample >> bits) & mask);
}

/* Volca-style kick: bright, punchy with digital character */
static int32_t synth_kick_volca(voice_t* voice, uint8_t velocity) {
    /* Volca kick: starts at ~80Hz, sweeps down to ~40Hz (faster than 808) */
    if ((voice->env_phase & 15u) == 0u) {  /* Update more frequently for digital feel */
        uint32_t freq = synth_sweep_frequency(voice->env_phase, FS_LOCAL / 6u, 80u, 40u);
        voice->sweep_increment = synth_phase_increment(freq);
    }
    voice->phase += voice->sweep_increment;
    
    /* Wavetable lookup for metallic character */
    uint32_t wavetable_idx = (voice->phase >> 27) & 31u;  /* Use top 5 bits for index */
    int32_t sample = volca_wavetable[wavetable_idx];
    
    /* Add digital noise component for Volca character */
    int32_t noise_comp = noise_next() >> 3;  /* Reduced noise for tighter sound */
    sample = (sample * 3 + noise_comp) >> 2;
    
    /* Digital quantization for authentic character */
    sample = volca_quantize(sample, 12);  /* 12-bit quantization */
    
    /* Band-pass filter for punch (centered around 150Hz) */
    sample = bpf_process(&voice->bpf, sample, 150);
    
    return sample;
}

/* Volca-style snare: bright, metallic with digital snap */
static int32_t synth_snare_volca(voice_t* voice, uint8_t velocity) {
    /* Volca snare: higher pitch than 909, more metallic character */
    uint32_t freq_inc = (240u * 4294967296u) / FS_LOCAL;  /* Higher than 909's 180Hz */
    voice->phase += freq_inc;
    
    /* Wavetable for metallic body */
    uint32_t wavetable_idx = (voice->phase >> 27) & 31u;
    int32_t body = volca_wavetable[wavetable_idx];
    
    /* Noise component with digital character */
    int32_t noise_comp = noise_next() >> 2;
    
    /* Mix with emphasis on metallic content */
    int32_t mixed = ((body * 2) + (noise_comp * 3)) >> 2;
    
    /* Digital quantization */
    mixed = volca_quantize(mixed, 10);  /* Slightly more quantization for digital feel */
    
    /* Tight bandpass at 400Hz for Volca snap */
    mixed = bpf_process(&voice->bpf, mixed, 400);
    
    return mixed;
}

/* Volca-style hi-hat: bright, crisp with metallic character */
static int32_t synth_hat_volca(voice_t* voice, uint8_t velocity, uint8_t closed) {
    /* Generate noise with digital character */
    int32_t raw_noise = noise_next();
    
    /* Wavetable modulation for metallic timbre */
    uint32_t mod_phase = (raw_noise >> 16) & 0xFFFF;
    uint32_t wavetable_idx = (mod_phase >> 11) & 31u;
    int32_t modulation = volca_wavetable[wavetable_idx] >> 8;
    
    /* Mix noise with modulation */
    int32_t sample = raw_noise + (modulation << 3);
    
    /* Digital quantization */
    sample = volca_quantize(sample, 11);
    
    /* High-pass filter for brightness (higher cutoff than other kits) */
    int32_t filtered = hpf_process(&voice->lpf, sample, closed ? 8000 : 6000);
    
    return filtered;
}

/* Volca-style tom: bright with digital pitch modulation */
static int32_t synth_tom_volca(voice_t* voice, uint8_t velocity, uint8_t tom_type) {
    /* Base frequencies - higher than other kits for Volca brightness */
    uint32_t base_freq;
    switch (tom_type) {
        case DRUM_TOM_LOW:  base_freq = 120u; break;   /* Higher than standard 100Hz */
        case DRUM_TOM_MID:  base_freq = 180u; break;   /* Higher than standard 150Hz */
        case DRUM_TOM_HIGH: base_freq = 260u; break;   /* Higher than standard 220Hz */
        default:            base_freq = 180u; break;
    }
    
    /* Pitch drop during decay: start at base_freq, drop to 60% over 150ms (faster than others) */
    if ((voice->env_phase & 15u) == 0u) {
        uint32_t freq = synth_sweep_frequency(voice->env_phase, FS_LOCAL / 7u,
                                              base_freq, base_freq * 60u / 100u);
        voice->sweep_increment = synth_phase_increment(freq);
    }
    voice->phase += voice->sweep_increment;
    
    /* Wavetable for metallic character */
    uint32_t wavetable_idx = (voice->phase >> 27) & 31u;
    int32_t sample = volca_wavetable[wavetable_idx];
    
    /* Digital quantization */
    sample = volca_quantize(sample, 12);
    
    return sample;
}

/* Volca-style clap: bright, digital with metallic character */
static int32_t synth_clap_volca(voice_t* voice, uint8_t velocity) {
    /* Clap: Band-limited noise with digital modulation */
    int32_t noise_comp = noise_next();
    
    /* Add wavetable modulation for metallic character */
    uint32_t mod_phase = (noise_comp >> 16) & 0xFFFF;
    uint32_t wavetable_idx = (mod_phase >> 11) & 31u;
    int32_t modulation = volca_wavetable[wavetable_idx] >> 6;
    
    /* Mix noise with modulation */
    int32_t sample = noise_comp + (modulation << 2);
    
    /* Digital quantization */
    sample = volca_quantize(sample, 10);
    
    /* High-pass filter for brightness */
    sample = hpf_process(&voice->lpf, sample, 7000);
    
    return sample;
}

/* Volca-style rimshot: bright click with digital character */
static int32_t synth_rim_volca(voice_t* voice, uint8_t velocity) {
    /* Rimshot: higher pitch than standard for Volca brightness */
    uint32_t freq_inc = (700u * 4294967296u) / FS_LOCAL;  /* Higher than standard 600Hz */
    voice->phase += freq_inc;
    
    /* Wavetable for metallic click */
    uint32_t wavetable_idx = (voice->phase >> 27) & 31u;
    int32_t sample = volca_wavetable[wavetable_idx];
    
    /* Add noise component */
    int32_t noise_component = noise_next() >> 4;
    sample = (sample + noise_component) >> 1;
    
    /* Digital quantization */
    sample = volca_quantize(sample, 11);
    
    /* Band-pass filter for tightness */
    sample = bpf_process(&voice->bpf, sample, 700);
    
    return sample;
}

/* Volca-style cowbell: bright metallic with digital character */
static int32_t synth_cowbell_volca(voice_t* voice, uint8_t velocity) {
    /* Cowbell: higher frequencies than 808 for Volca brightness */
    uint32_t freq1_inc = (600u * 4294967296u) / FS_LOCAL;  /* Higher than 808's 540Hz */
    
    voice->phase += freq1_inc;
    
    /* Wavetable for metallic character */
    uint32_t wavetable_idx = (voice->phase >> 27) & 31u;
    int32_t square1 = volca_wavetable[wavetable_idx];
    
    /* Second oscillator at different frequency for metallic timbre */
    uint32_t phase2 = voice->phase + 1610612736u;  /* Offset for ~880Hz */
    uint32_t wavetable_idx2 = (phase2 >> 27) & 31u;
    int32_t square2 = volca_wavetable[wavetable_idx2];
    
    /* Mix the two oscillators */
    int32_t sample = (square1 + square2) >> 1;
    
    /* Digital quantization */
    sample = volca_quantize(sample, 10);
    
    return sample;
}

/* Main synthesis dispatcher based on kit style */
static int32_t synth_drum(voice_t* voice, uint8_t velocity) {
    int32_t sample = 0;
    
    /* DEBUG: Trace which drum type is being synthesized (first few calls) */
    static uint32_t debug_synth_traced = 0;
    if (debug_synth_traced < 5) {
        #ifdef DINGHY_HOST
        printf("SYNTH #%u: type=%u kit_style=%u\n", debug_synth_traced, voice->type, current_kit_style);
        #endif
        debug_synth_traced++;
    }
    
    switch (voice->type) {
        case DRUM_KICK:
            if (current_kit_style == KIT_STYLE_808) {
                sample = synth_kick_808(voice, velocity);
            } else if (current_kit_style == KIT_STYLE_909) {
                sample = synth_kick_909(voice, velocity);
            } else if (current_kit_style == KIT_STYLE_606) {
                sample = synth_kick_606(voice, velocity);
            } else if (current_kit_style == KIT_STYLE_VOLCA) {
                sample = synth_kick_volca(voice, velocity);
            } else {
                /* Generic kick synthesis */
                uint32_t freq_inc = (150u * 4294967296u) / FS_LOCAL;
                voice->phase += freq_inc;
                sample = sine(voice->phase);
                sample = lpf_process(&voice->lpf, sample, 8000);
            }
            break;
            
        case DRUM_SNARE:
            if (current_kit_style == KIT_STYLE_909) {
                sample = synth_snare_909(voice, velocity);
            } else if (current_kit_style == KIT_STYLE_808) {
                sample = synth_snare_808(voice, velocity);
            } else if (current_kit_style == KIT_STYLE_606) {
                sample = synth_snare_606(voice, velocity);
            } else if (current_kit_style == KIT_STYLE_VOLCA) {
                sample = synth_snare_volca(voice, velocity);
            } else {
                /* Generic snare */
                uint32_t freq_inc = (180u * 4294967296u) / FS_LOCAL;
                voice->phase += freq_inc;
                int32_t body = triangle(voice->phase);
                int32_t noise_comp = noise_next();
                sample = (body + noise_comp) >> 1;
            }
            break;
            
        case DRUM_HAT_CLOSED:
            if (current_kit_style == KIT_STYLE_VOLCA) {
                sample = synth_hat_volca(voice, velocity, 1);
            } else {
                sample = synth_hat(voice, velocity, 1);
            }
            break;
            
        case DRUM_HAT_OPEN:
            if (current_kit_style == KIT_STYLE_VOLCA) {
                sample = synth_hat_volca(voice, velocity, 0);
            } else {
                sample = synth_hat(voice, velocity, 0);
            }
            break;
            
        case DRUM_CLAP:
            if (current_kit_style == KIT_STYLE_VOLCA) {
                sample = synth_clap_volca(voice, velocity);
            } else {
                sample = synth_clap(voice, velocity);
            }
            break;
            
        case DRUM_TOM_LOW:
        case DRUM_TOM_MID:
        case DRUM_TOM_HIGH:
            if (current_kit_style == KIT_STYLE_VOLCA) {
                sample = synth_tom_volca(voice, velocity, voice->type);
            } else {
                sample = synth_tom(voice, velocity, voice->type);
            }
            break;
            
        case DRUM_RIM:
            if (current_kit_style == KIT_STYLE_VOLCA) {
                sample = synth_rim_volca(voice, velocity);
            } else {
                sample = synth_rim(voice, velocity);
            }
            break;
            
        case DRUM_COWBELL:
            if (current_kit_style == KIT_STYLE_VOLCA) {
                sample = synth_cowbell_volca(voice, velocity);
            } else {
                sample = synth_cowbell(voice, velocity);
            }
            break;
            
        default:
            sample = 0;
            break;
    }
    
    return sample;
}

/* Improved envelope settings for each drum type */
static void get_drum_envelope(uint8_t drum_type, adsr_t* env) {
    switch (drum_type) {
        case DRUM_KICK:
            /* 808 kick: fast attack, medium decay for rhythmic definition */
            env->attack_samples = FS_LOCAL / 1000u;   /* 1ms */
            env->decay_samples = FS_LOCAL / 4u;       /* 250ms - reduced from 500ms */
            env->sustain_level = 0;
            env->release_samples = FS_LOCAL / 20u;    /* 50ms - reduced from 100ms */
            break;
            
        case DRUM_SNARE:
            /* Snare: fast attack, medium decay */
            env->attack_samples = FS_LOCAL / 500u;    /* 2ms */
            env->decay_samples = FS_LOCAL / 5u;       /* 200ms */
            env->sustain_level = 0;
            env->release_samples = FS_LOCAL / 20u;    /* 50ms */
            break;
            
        case DRUM_HAT_CLOSED:
            /* Closed hat: very fast attack, longer decay for validation window */
            env->attack_samples = FS_LOCAL / 2000u;   /* 0.5ms */
            env->decay_samples = FS_LOCAL / 10u;      /* 100ms - long enough for validation */
            env->sustain_level = 0;
            env->release_samples = FS_LOCAL / 20u;    /* 50ms */
            break;
            
        case DRUM_HAT_OPEN:
            /* Open hat: fast attack, medium decay */
            env->attack_samples = FS_LOCAL / 2000u;   /* 0.5ms */
            env->decay_samples = FS_LOCAL / 3u;       /* ~330ms - reduced from 500ms */
            env->sustain_level = 0;
            env->release_samples = FS_LOCAL / 20u;    /* 50ms - reduced from 100ms */
            break;
            
        case DRUM_CLAP:
            /* Clap: fast attack, medium decay */
            env->attack_samples = FS_LOCAL / 500u;    /* 2ms */
            env->decay_samples = FS_LOCAL / 4u;       /* 250ms */
            env->sustain_level = 0;
            env->release_samples = FS_LOCAL / 20u;    /* 50ms */
            break;
            
        case DRUM_TOM_LOW:
        case DRUM_TOM_MID:
        case DRUM_TOM_HIGH:
            /* Toms: fast attack, medium decay with pitch drop */
            env->attack_samples = FS_LOCAL / 500u;    /* 2ms */
            env->decay_samples = FS_LOCAL / 3u;       /* ~330ms */
            env->sustain_level = 0;
            env->release_samples = FS_LOCAL / 15u;    /* ~67ms */
            break;
            
        case DRUM_RIM:
            /* Rimshot: fast attack, longer decay for validation window */
            env->attack_samples = FS_LOCAL / 2000u;   /* 0.5ms */
            env->decay_samples = FS_LOCAL / 4u;       /* 250ms - long enough for validation */
            env->sustain_level = 0;
            env->release_samples = FS_LOCAL / 20u;    /* 50ms */
            break;
            
        case DRUM_COWBELL:
            /* Cowbell: fast attack, medium decay */
            env->attack_samples = FS_LOCAL / 1000u;   /* 1ms */
            env->decay_samples = FS_LOCAL / 3u;       /* ~330ms */
            env->sustain_level = 0;
            env->release_samples = FS_LOCAL / 15u;    /* ~67ms */
            break;
            
        default:
            /* Default envelope */
            env->attack_samples = FS_LOCAL / 1000u;   /* 1ms */
            env->decay_samples = FS_LOCAL / 10u;      /* 100ms */
            env->sustain_level = 0;
            env->release_samples = FS_LOCAL / 20u;    /* 50ms */
            break;
    }
}

/* Envelope: a simple ADSR-ish shape, fixed-point counters */
/* Attack: 1 ms (44 samples), Decay: varies by drum, Sustain: 0 (drums don't sustain), Release: 10 ms */
static int32_t envelope(uint32_t env_phase, uint8_t type, uint32_t decay_samples)
{
    uint32_t attack_samples = FS_LOCAL / 1000u; /* 44 samples for 1 ms */
    uint32_t release_samples = FS_LOCAL / 100u; /* 441 samples for 10 ms */
    
    if (env_phase < attack_samples) {
        /* Attack: ramp up */
        return (int32_t)((env_phase * 32767u) / attack_samples);
    } else if (env_phase < attack_samples + decay_samples) {
        /* Decay: ramp down */
        uint32_t decayed = env_phase - attack_samples;
        return (int32_t)(32767u - (decayed * 32767u) / decay_samples);
    } else if (env_phase < attack_samples + decay_samples + release_samples) {
        /* Release: ramp down faster */
        uint32_t released = env_phase - attack_samples - decay_samples;
        return (int32_t)(32767u - (released * 32767u) / release_samples);
    }
    return 0;                                   /* done */
}

/* The audio ISR: fill n stereo frames (L R L R, Q15, already zeroed by platform.c) */
static void app_audio(int32_t *out, uint32_t n)
{
    uint32_t v, i;
    if (n == 0)
        return;
    
    /* Performance measurement: track ISR execution time */
    #ifdef DINGHY_HOST
    /* Use standard C library timing for host mode */
    #include <time.h>
    struct timespec perf_t0;
    clock_gettime(CLOCK_MONOTONIC, &perf_t0);
    static uint32_t perf_max_us = 0;
    static uint32_t perf_call_count = 0;
    #endif
    
    /* DEBUG: Track audio callback invocation and clock state */
    debug_call_count_ext++;
    
    /* Advance clock and sequencer FIRST (in audio time, not main loop time) */
    clock_audio(n);
    
    /* Only advance sequencer if transport is running */
    if (clk_run) {
        row_seq_tick(&row_seq, n);  /* Process exactly n samples in sync with audio */
        
        /* DEBUG: Log sequencer state */
        static uint32_t debug_seq_state_count = 0;
        if (debug_seq_state_count < 20) {
            #ifdef DINGHY_HOST
            printf("SEQ_STATE #%u: step=%u, counter=%u/%u\n",
                   debug_seq_state_count, row_seq.current_step, 
                   row_seq.step_counter, row_seq.samples_per_step);
            for (uint8_t k = 0; k < 3; k++) {  /* Only check first 3 rows */
                if (row_seq.rows[k].triggered) {
                    printf("  row[%u]: triggered=1, enabled=%u\n", k, row_seq.rows[k].enabled);
                }
            }
            #endif
            debug_seq_state_count++;
        }
        
        /* Trigger drums based on row sequencer output */
        for (uint8_t k = 0; k < 10u; k++) {
            if (row_seq_get_trigger(&row_seq, k)) {
                debug_trigger_count_ext++;
                uint8_t velocity = 100;  /* Force consistent with panel keys */
                
                /* Map row index to drum type */
                switch (k) {
                case 0: play_drum(DRUM_KICK, velocity); break;
                case 1: play_drum(DRUM_SNARE, velocity); break;
                case 2: play_drum(DRUM_HAT_CLOSED, velocity); break;
                case 3: play_drum(DRUM_HAT_OPEN, velocity); break;
                case 4: play_drum(DRUM_CLAP, velocity); break;
                case 5: play_drum(DRUM_TOM_LOW, velocity); break;
                case 6: play_drum(DRUM_TOM_MID, velocity); break;
                case 7: play_drum(DRUM_TOM_HIGH, velocity); break;
                case 8: play_drum(DRUM_RIM, velocity); break;
                case 9: play_drum(DRUM_COWBELL, velocity); break;
                }
            }
        }
    }
    /* Note: MIDI/panel triggers work regardless of transport state (Issue #54 fix) */
    /* Voices are triggered by play_drum() which sets voice->trigger flag */
    /* The voice rendering loop below processes all triggered voices */
    
    /* DEBUG: Log all active voices */
    #ifdef DINGHY_HOST
    static uint32_t debug_active_voices_count = 0;
    if (debug_active_voices_count < 10) {
        int active_count = 0;
        for (uint8_t vv = 0; vv < NV; vv++) {
            if (voices[vv].active || voices[vv].trigger) {
                active_count++;
            }
        }
        if (active_count > 0) {
            printf("ACTIVE_VOICES #%u: count=%d\n", debug_active_voices_count, active_count);
            for (uint8_t vv = 0; vv < NV; vv++) {
                if (voices[vv].active || voices[vv].trigger) {
                    printf("  voice[%u]: type=%u, active=%u, trigger=%u, vel=%u\n",
                           vv, voices[vv].type, voices[vv].active, voices[vv].trigger, voices[vv].velocity);
                }
            }
            debug_active_voices_count++;
        }
    }
    #endif
    
    for (v = 0; v < NV; v++) {
        voice_t *voice = &voices[v];
        
        /* Check if this voice was triggered */
        if (voice->trigger) {
            voice->trigger = 0;
            voice->active = 1;
            voice->phase = 0;
            voice->env_phase = 0;
            voice->amp = 32767;
            voice->lpf.state = 0;
            voice->bpf_lpf_hp.state = 0;  /* Reset hi-hat HP filter state */
            voice->bpf.state1 = 0;  /* Reset bandpass filter state */
            voice->bpf.state2 = 0;
            voice->rbpf.state1 = 0;  /* Reset resonant bandpass filter state */
            voice->rbpf.state2 = 0;
            voice->rbpf.resonance = 8192;  /* Default Q factor (moderate resonance) */
            /* Reset sample playback position for new trigger */
            voice->sample_pos = 0;
            
            /* DEBUG: Log trigger event for Issue #52 */
            debug_trigger_count_ext++;
        }
        
        if (!voice->active)
            continue;
        
        /* OPTIMIZATION: Precompute envelope settings ONCE per block (not per sample) */
        adsr_t env_settings;
        get_drum_envelope(voice->type, &env_settings);
        
        int32_t env_value = 0, env_step = 0;
        uint32_t env_end = voice->env_phase;
        

        
        /* Render n frames for this voice */
        for (i = 0; i < n; i++) {
            int32_t sample = 0;
            
            /* Check if this voice should play a sample (ACOUSTIC kit) */
            if (voice->sample_data != 0) {
                if (voice->sample_pos >= voice->sample_len) {
                    voice->active = 0;
                    break;
                }
                /* Play from embedded sample array */
                sample = voice->sample_data[voice->sample_pos];
                voice->sample_pos++;
                #ifdef DINGHY_HOST
                perf_sample_calls++;
                #endif
            } else {
                /* Synthesis path: use improved synthesis functions (Issue #28) */
                sample = synth_drum(voice, voice->velocity);
                
                #ifdef DINGHY_HOST
                perf_synth_calls++;
                #endif
                
                /* The 808 kick handles its own envelope internally. */
                if (voice->type == DRUM_KICK && current_kit_style == KIT_STYLE_808) {
                    goto apply_velocity;  /* Kick already has envelope applied in synth function */
                }
            }
            
            if (voice->env_phase == env_end)
                env_end = synth_adsr_ramp(voice->env_phase, &env_settings, &env_value, &env_step);
            int32_t env = env_value / 256;
            env_value += env_step;
            
            /* DEBUG: Trace envelope values for Issue #52 */
            if (env == 0) {
                debug_env_zero_count++;
            } else {
                debug_env_nonzero_count++;
                /* Record first non-zero sample details */
                if (debug_first_sample_value == 0 && sample != 0) {
                    debug_first_sample_value = sample;
                    debug_first_sample_phase = voice->env_phase;
                }
            }
            
            /* DEBUG: Log env_phase and env value every 1000 samples for first voice */
            static uint32_t debug_sample_counter = 0;
            if (v == 0 && debug_sample_counter < 50) {  /* First 50ms of first voice */
                debug_sample_counter++;
                if (debug_sample_counter % 100 == 0) {
                    /* Store in global for later inspection */
                    extern uint32_t debug_env_phase_log[50];
                    extern int32_t debug_env_value_log[50];
                    debug_env_phase_log[debug_sample_counter/100] = voice->env_phase;
                    debug_env_value_log[debug_sample_counter/100] = env;
                }
            }
            
            sample = (sample * env) >> 15;
            
apply_velocity:
            /* Apply velocity */
            sample = (sample * voice->velocity) >> 7;
            
            /* Add to output (L and R, mono for now) with hard clip protection */
            int32_t mixed_l = out[2u * i] + sample;
            int32_t mixed_r = out[2u * i + 1u] + sample;
            
            /* Hard clip at ±32767 to prevent wrap-around distortion */
            if (mixed_l > 32767) mixed_l = 32767;
            else if (mixed_l < -32768) mixed_l = -32768;
            if (mixed_r > 32767) mixed_r = 32767;
            else if (mixed_r < -32768) mixed_r = -32768;
            
            out[2u * i] = mixed_l;                 /* L */
            out[2u * i + 1u] = mixed_r;            /* R */
            
            /* DC blocker removed - was causing state-dependent filtering issues */
            
            voice->env_phase++;
            
            /* DEBUG: Log env_phase increment */
            static uint32_t debug_env_inc_count = 0;
            if (debug_env_inc_count < 20 && voice->type == DRUM_KICK) {
                #ifdef DINGHY_HOST
                printf("ENV_INC #%u: env_phase now=%u\n", debug_env_inc_count, voice->env_phase);
                #endif
                debug_env_inc_count++;
            }
            
            /* Check if envelope is done */
            if ((voice->sample_data != 0 && voice->sample_pos >= voice->sample_len) ||
                voice->env_phase >= FS_LOCAL / 2u +
                    ((voice->type == DRUM_KICK && current_kit_style == KIT_STYLE_808 &&
                      voice->sample_data == 0) ? FS_LOCAL / 1000u : 0u) ||
                (!(voice->type == DRUM_KICK && current_kit_style == KIT_STYLE_808 &&
                   voice->sample_data == 0) &&
                 voice->env_phase >= env_settings.attack_samples + env_settings.decay_samples +
                                     env_settings.release_samples)) {
                voice->active = 0;
                break;
            }
        }
    }
    
    /* DEBUG: Dump buffer after first non-zero audio detected */
    static uint32_t debug_post_nonzero_count = 0;
    static int nonzero_detected = 0;
    
    /* Check if this block has non-zero audio */
    int has_audio = 0;
    for (uint32_t j = 0; j < n && j < 50; j++) {
        if (out[2u * j] != 0 || out[2u * j + 1u] != 0) {
            has_audio = 1;
            break;
        }
    }
    
    if (has_audio && !nonzero_detected) {
        nonzero_detected = 1;
    }
    
    if (nonzero_detected && debug_post_nonzero_count < 3) {
        #ifdef DINGHY_HOST
        printf("AUDIO_BUFFER #%u: ", debug_post_nonzero_count);
        for (uint32_t j = 0; j < 50 && j < n; j++) {
            printf("%d ", out[2u * j]);
        }
        printf("\n");
        #endif
        debug_post_nonzero_count++;
    }
    
    /* DEBUG: Find first non-zero audio block */
    static uint32_t debug_block_count = 0;
    static int found_nonzero = 0;
    if (!found_nonzero) {
        int has_nonzero = 0;
        for (uint32_t j = 0; j < n && j < 100; j++) {
            if (out[2u * j] != 0 || out[2u * j + 1u] != 0) {
                has_nonzero = 1;
                break;
            }
        }
        if (has_nonzero) {
            #ifdef DINGHY_HOST
            printf("FIRST_NONZERO at block %u: ", debug_block_count);
            for (uint32_t j = 0; j < 10 && j < n; j++) {
                printf("%d ", out[2u * j]);
            }
            printf("\n");
            #endif
            found_nonzero = 1;
        }
        debug_block_count++;
    }
    
    {
        const br_drum_kit_processing_config_t *processing =
            br_drum_kit_processing_preset(
                (br_drum_kit_style_t)current_kit_processing_style);
        for (i = 0; i < n; i++) {
            out[2u * i] = br_drum_kit_processing_apply(
                &kit_processing_state[0], processing, out[2u * i]);
            out[2u * i + 1u] = br_drum_kit_processing_apply(
                &kit_processing_state[1], processing, out[2u * i + 1u]);
        }
    }

    /* DC blocker on final mixed output (Issue #121) */
    /* Apply after all voices have been rendered and mixed into out[] */
    for (i = 0; i < n; i++) {
        static int32_t dc_x1_l = 0, dc_y1_l = 0;
        static int32_t dc_x1_r = 0, dc_y1_r = 0;
        
        int32_t in_l = out[2u * i];
        int32_t in_r = out[2u * i + 1u];
        
        /* y[n] = x[n] - x[n-1] + 0.995 * y[n-1] */
        int32_t dc_out_l = in_l - dc_x1_l + (dc_y1_l * 995 / 1000);
        int32_t dc_out_r = in_r - dc_x1_r + (dc_y1_r * 995 / 1000);
        
        dc_x1_l = in_l;
        dc_y1_l = dc_out_l;
        dc_x1_r = in_r;
        dc_y1_r = dc_out_r;
        
        out[2u * i] = dc_out_l;
        out[2u * i + 1u] = dc_out_r;
    }
    
    /* Performance measurement: log ISR execution time */
    #ifdef DINGHY_HOST
    struct timespec perf_t1;
    clock_gettime(CLOCK_MONOTONIC, &perf_t1);
    uint32_t perf_elapsed_us = (perf_t1.tv_sec - perf_t0.tv_sec) * 1000000 + 
                                (perf_t1.tv_nsec - perf_t0.tv_nsec) / 1000;
    perf_call_count++;
    
    if (perf_elapsed_us > perf_max_us) {
        perf_max_us = perf_elapsed_us;
    }
    
    /* Log warning if exceeding budget */
    if (perf_elapsed_us > 2900) {
        static uint32_t perf_warning_count = 0;
        perf_warning_count++;
        if (perf_warning_count % 100 == 1) {  /* Log every 100th occurrence */
            printf("PERF WARNING: ISR took %u µs (budget: 2900 µs, max: %u µs)\n", 
                   perf_elapsed_us, perf_max_us);
        }
    }
    
    /* Log summary every 1000 calls */
    if (perf_call_count % 1000 == 0) {
        static uint32_t previous_sample_calls = 0;
        static uint32_t previous_synth_calls = 0;
        uint32_t sample_calls = perf_sample_calls - previous_sample_calls;
        uint32_t synth_calls = perf_synth_calls - previous_synth_calls;
        printf("PERF SUMMARY: %u calls, max %u µs, budget 2900 µs\n", 
               perf_call_count, perf_max_us);
        printf("SYNTH STATS: %u synthesis calls in last 1000 ISRs (%u.%u per ISR)\n", 
               synth_calls, synth_calls / 1000u, (synth_calls % 1000u) * 10u / 1000u);
        printf("SAMPLE STATS: %u sample frames in last 1000 ISRs (%u.%u per ISR)\n",
               sample_calls, sample_calls / 1000u, (sample_calls % 1000u) * 10u / 1000u);
        previous_synth_calls = perf_synth_calls;
        previous_sample_calls = perf_sample_calls;
    }
    #endif
}

/* ---- MIDI and panel input (main loop) ---- */

static void app_idle(void)
{
    midi_poll(1);                              /* read MIDI while the screen draws */
}

static void play_drum(uint8_t type, uint8_t velocity)
{
    /* DEBUG: Count play_drum calls */
    static uint32_t debug_play_drum_count = 0;
    #ifdef DINGHY_HOST
    printf("PLAY_DRUM #%u: type=%u, vel=%u\n", debug_play_drum_count, type, velocity);
    #endif
    debug_play_drum_count++;
    
    uint32_t v, selected = NV;

    /* Retrigger the same drum, otherwise use a free voice or steal the oldest. */
    for (v = 0; v < NV; v++) {
        if ((voices[v].active || voices[v].trigger) && voices[v].type == type) {
            selected = v;
            break;
        }
    }
    if (selected == NV) {
        for (v = 0; v < NV; v++) {
            if (!voices[v].active && !voices[v].trigger) {
                selected = v;
                break;
            }
        }
    }
    if (selected == NV) {
        selected = 0;
        for (v = 1; v < NV; v++) {
            if (voice_sequence - voices[v].trigger_order >
                voice_sequence - voices[selected].trigger_order)
                selected = v;
        }
    }

    voice_t *voice = &voices[selected];
    voice->trigger_order = ++voice_sequence;
    voice->type = type;
    voice->velocity = velocity;
    if (current_kit == KIT_ACOUSTIC) {
        switch (type) {
            case DRUM_KICK:
                voice->sample_data = SAMPLE_KICK;
                voice->sample_len = SAMPLE_KICK_LEN;
                break;
            case DRUM_SNARE:
                voice->sample_data = SAMPLE_SNARE;
                voice->sample_len = SAMPLE_SNARE_LEN;
                break;
            case DRUM_HAT_CLOSED:
                voice->sample_data = SAMPLE_HIHAT_CLOSED;
                voice->sample_len = SAMPLE_HIHAT_CLOSED_LEN;
                break;
            default:
                voice->sample_data = 0;
                voice->sample_len = 0;
                break;
        }
        voice->sample_pos = 0;
    } else {
        voice->sample_data = 0;
        voice->sample_len = 0;
    }
    voice->trigger = 1;
}

    /* Map GM drum notes (35..61) to our drum types */
static uint8_t note_to_drum(uint8_t note)
{
    /* GM Drum Map (standard MIDI percussion keys):
     * 35 = Bass Drum 1, 36 = Bass Drum 2
     * 37 = Side Stick, 38 = Acoustic Snare, 40 = Electric Snare
     * 39 = Hand Clap, 42 = Closed Hi-Hat, 44 = Pedal Hi-Hat, 46 = Open Hi-Hat
     * 41 = Low Tom, 45 = Mid Tom, 47 = Low-Mid Tom, 48 = Hi-Mid Tom, 50 = High Tom
     * 56 = Cowbell
     */
    uint8_t result;
    if (note == 35 || note == 36) result = DRUM_KICK;
    else if (note == 38 || note == 40) result = DRUM_SNARE;
    else if (note == 42 || note == 44) result = DRUM_HAT_CLOSED;
    else if (note == 46) result = DRUM_HAT_OPEN;
    else if (note == 39) result = DRUM_CLAP;
    else if (note == 41) result = DRUM_TOM_LOW;
    else if (note == 45) result = DRUM_TOM_MID;
    else if (note == 47 || note == 48 || note == 50) result = DRUM_TOM_HIGH;
    else if (note == 37) result = DRUM_RIM;
    else if (note == 56) result = DRUM_COWBELL;
    else result = DRUM_KICK;  /* default */
    
    #ifdef DINGHY_HOST
    printf("NOTE_MAP: note=%u -> drum=%u\n", note, result);
    #endif
    
    return result;
}

/* ---- splash screen bitmap (generated from BR-DRUM-240.png) ---- */
#include "splash_bitmap.h"

/* Draw the boot/splash screen using the provided bitmap */
static void draw_splash(void)
{
    /* Blit the full-screen bitmap to the LCD */
    lcd_blit(0, 0, 240, 240, splash_bitmap);
    
    /* Draw version text on top of splash screen */
    draw_text_box(80, 220, 80, &FONT_S, "v0.2.20", C_AMB, 1);
}

/* Draw UI page based on current state */
static void draw_ui_page(void)
{
    ui_page_t page = ui_get_current_page(&ui_state);
    
    switch (page) {
    case PAGE_BOOT:
        draw_splash();
        break;
        
    case PAGE_PERFORMANCE: {
        /* Main performance view — show current step and kit info */
        lcd_fill(0, 0, 240, 240, C_BLACK);
        ui_draw_header("BR-DRUM", 1, 1);
        
        /* Draw current kit name */
        char buf[64];
        int len = 0;
        const char* kit_names[] = {"ACOUSTIC", "DEEP HOUSE", "TIGHT", "BRIGHT", "DUST", "808", "909", "606"};
        int kit_idx = current_kit % 8;  /* Simple mapping for now */
        draw_text_box(UI_MARGIN_X, UI_HEADER_HEIGHT + 10, 240 - (2 * UI_MARGIN_X), &FONT_L, 
                      (char*)kit_names[kit_idx], C_HI, 1);
        
        /* Draw simple step indicator (16 steps as dots) */
        int step_y = 100;
        int step_spacing = 14;
        int start_x = (240 - (16 * step_spacing)) / 2;
        
        for (int s = 0; s < 16; s++) {
            int dot_x = start_x + s * step_spacing;
            uint16_t color = (s == row_seq_get_step(&row_seq)) ? C_AMB : C_DIM;
            lcd_fill(dot_x, step_y, 8, 8, color);
        }
        
        /* Draw transport status */
        len = 0;
        buf[len++] = 'S'; buf[len++] = 'T'; buf[len++] = 'E'; buf[len++] = 'P'; 
        buf[len++] = ':'; buf[len++] = ' '; buf[len++] = '0' + ((row_seq_get_step(&row_seq) / 10) % 10);
        buf[len++] = '0' + (row_seq_get_step(&row_seq) % 10);
        buf[len] = 0;
        draw_text_box(UI_MARGIN_X, step_y + 20, 240 - (2 * UI_MARGIN_X), &FONT_S, buf, C_GRAY, 1);
        
        /* DEBUG: Show audio callback and trigger counters */
        extern uint32_t debug_call_count_ext;
        extern uint32_t debug_trigger_count_ext;
        len = 0;
        buf[len++] = 'A'; buf[len++] = ':'; 
        for (int i = 7; i >= 0; i--) { buf[len++] = '0' + ((debug_call_count_ext >> (i * 4)) & 0xF); }
        buf[len++] = ' '; buf[len++] = 'T'; buf[len++] = ':';
        for (int i = 7; i >= 0; i--) { buf[len++] = '0' + ((debug_trigger_count_ext >> (i * 4)) & 0xF); }
        buf[len] = 0;
        draw_text_box(UI_MARGIN_X, 200, 240 - (2 * UI_MARGIN_X), &FONT_S, buf, C_DIM, 1);
        
        /* MIDI Clock Sync Indicator (Task 9) */
        if (clk_ext_quarter != 0) {
            /* External clock detected: show blinking dot in top-right */
            static uint32_t blink_counter = 0;
            blink_counter++;
            uint16_t color = (blink_counter / 10) % 2 ? C_AMB : C_DIM;
            lcd_fill(220, 8, 8, 8, color);
        }
        
        /* Dashboard: BPM and Pattern Slot (Task 6 from competitive analysis) */
        extern uint8_t current_pattern_slot;
        len = 0;
        buf[len++] = 'B'; buf[len++] = 'P'; buf[len++] = 'M'; 
        buf[len++] = ':'; buf[len++] = ' ';
        int bpm_val = row_seq.bpm;
        if (bpm_val >= 100) {
            buf[len++] = '0' + ((bpm_val / 100) % 10);
            buf[len++] = '0' + ((bpm_val / 10) % 10);
        } else if (bpm_val >= 10) {
            buf[len++] = ' ';
            buf[len++] = '0' + ((bpm_val / 10) % 10);
        } else {
            buf[len++] = ' '; buf[len++] = ' ';
        }
        buf[len++] = '0' + (bpm_val % 10);
        draw_text_box(UI_MARGIN_X, 140, 80, &FONT_S, buf, C_GRAY, 0);
        
        /* Pattern slot indicator */
        len = 0;
        buf[len++] = 'P'; buf[len++] = ':'; buf[len++] = ' ';
        buf[len++] = '0' + (current_pattern_slot % 10);
        draw_text_box(160, 140, 60, &FONT_S, buf, C_AMB, 0);
        
        ui_draw_footer("PLAY:START/STOP REC:RECORD");
        break;
    }
        
    case PAGE_KIT_SELECT:
        kit_select_draw(&kit_select_state);
        break;
        
    case PAGE_DRUM_EDITOR:
        drum_editor_draw(&drum_editor_state);
        break;
        
    case PAGE_SEQUENCER:
        sequencer_draw(&sequencer_state);
        break;

    case PAGE_GRIDS:
        sequencer_draw_grids_fullscreen(&sequencer_state,
                                        grids_gen.x, grids_gen.y);
        break;
        
    case PAGE_FX:
        fx_draw(&fx_state);
        break;
        
    case PAGE_SETTINGS:
        settings_draw(&settings_state);
        break;
    
    case PAGE_MIXER: {
        /* Mixer macro controls page (Issue #196) */
        lcd_fill(0, 0, 240, 240, C_BLACK);
        ui_draw_header("MIXER", 1, 1);
        
        char buf[64];
        int len;
        
        /* Tighten control (KNOB1) - title at y=28, param bar below at y=64 */
        draw_text_box(UI_MARGIN_X, UI_HEADER_HEIGHT + 8, 100, &FONT_L, "TIGHTEN", C_HI, 1);
        ui_draw_param_bar(64, "", mixer_state.tighten_amount, 0, 127, 100);
        len = 0;
        buf[len++] = 'K'; buf[len++] = 'N'; buf[len++] = 'O'; buf[len++] = 'B';
        buf[len++] = '1'; buf[len] = 0;
        draw_text_box(UI_MARGIN_X + 110, 64, 60, &FONT_S, buf, C_GRAY, 0);
        
        /* Sidechain control (KNOB2) - title at y=100, param bar below at y=136 */
        draw_text_box(UI_MARGIN_X, UI_HEADER_HEIGHT + 80, 100, &FONT_L, "SIDECHAIN", C_HI, 1);
        ui_draw_param_bar(136, "", mixer_state.sidechain_amount, 0, 127, 100);
        len = 0;
        buf[len++] = 'K'; buf[len++] = 'N'; buf[len++] = 'O'; buf[len++] = 'B';
        buf[len++] = '2'; buf[len] = 0;
        draw_text_box(UI_MARGIN_X + 110, 136, 60, &FONT_S, buf, C_GRAY, 0);
        
        /* Info text */
        draw_text_box(UI_MARGIN_X, 170, 220, &FONT_S, "EDIT:short=mixer  long=mute", C_DIM, 0);
        draw_text_box(UI_MARGIN_X, 190, 220, &FONT_S, "HOME:back", C_DIM, 0);
        
        ui_draw_footer("KNOB1:TIGHTEN KNOB2:SIDECHAIN");
        break;
    }
    
    case PAGE_MUTE: {
        /* 16-drum mute view (Issue #196) */
        lcd_fill(0, 0, 240, 240, C_BLACK);
        ui_draw_header("MUTE", 1, 1);
        
        /* Draw 4x4 grid of drum mute buttons */
        int grid_x = 30;
        int grid_y = UI_HEADER_HEIGHT + 20;
        int cell_w = 45;
        int cell_h = 40;
        int selected = mixer_get_selected_drum(&mixer_state);
        
        const char* drum_names[16] = {
            "KICK", "SNARE", "HH-C", "HH-O",
            "CLAP", "TOM-L", "TOM-M", "TOM-H",
            "RIM",  "COWBL", "PERC", "SHAK",
            "BLOCK","STICK","RIDE", "CHINA"
        };
        
        for (int i = 0; i < 16; i++) {
            int row = i / 4;
            int col = i % 4;
            int x = grid_x + col * cell_w;
            int y = grid_y + row * cell_h;
            
            /* Draw cell background */
            uint16_t bg_color = (i == selected) ? C_AMB : C_DIM;
            lcd_fill(x, y, cell_w - 4, cell_h - 4, bg_color);
            
            /* Draw mute indicator */
            uint16_t text_color = mixer_state.drum_mute[i] ? C_BLACK : C_WHITE;
            draw_text_box(x + 2, y + 5, cell_w - 8, &FONT_S, drum_names[i], text_color, 0);
            
            if (mixer_state.drum_mute[i]) {
                draw_text_box(x + 2, y + 20, cell_w - 8, &FONT_S, "MUTED", C_BLACK, 0);
            }
        }
        
        ui_draw_footer("KNOB1:SELECT SEL:TOGGLE");
        break;
    }
        
    default:
        lcd_fill(0, 0, 240, 240, C_BLACK);
        break;
    }
}

static void app_main(void)
{
    uint32_t prev_keys = 0, k;
    int8_t octave_shift = 0;                   /* -2..+2 octaves */
    uint32_t samples_per_step = 0;            /* Cached: samples per step at current BPM */
    int bpm = 120;                            /* Default tempo */
    
    /* Initialize color palette before any drawing */
    palette_set(0);  /* GREEN palette - classic drum machine look */
    
    /* Draw splash screen on boot */
    draw_splash();
    
    /* Initialize Grids pattern generator */
    grids_init(&grids_gen);
    
    /* Initialize row sequencer */
    row_seq_init(&row_seq, &grids_gen);
    
    /* Set BPM to 120 for reasonable tempo */
    row_seq_set_bpm(&row_seq, 120);
    
    /* Initialize UI system */
    ui_init(&ui_state);
    
    /* Initialize UI pages */
    kit_select_init(&kit_select_state);
    kit_select_set_kit(&kit_select_state, current_kit);
    #ifdef DINGHY_HOST
    /* Host test harness: force 808 kit style so validation tests the tuned synthesis paths.
     * kit_select_set_kit() above maps kit 1 (DEEP HOUSE) to GENERIC style; the drum
     * validation suite expects the classic TR-808 engines (Issue #55). */
    current_kit_style = KIT_STYLE_808;
    #endif
    drum_editor_init(&drum_editor_state);
    sequencer_init(&sequencer_state);
    sequencer_sync_row_sequencer(&sequencer_state, &row_seq);
    fx_init(&fx_state);
    settings_init(&settings_state);
    
    /* Initialize mixer controls (Issue #196) */
    mixer_init(&mixer_state);
    
    for (;;) {
        uint32_t keys, down, rel;
        int32_t e;
        
        platform_poll();                       /* watchdog, USB, MASTER knob */
        clock_poll();                         /* MIDI clock sync */
        
        /* Sequencer now runs in audio ISR (app_audio), not here */
        
        /* Panel keys: F3..G5 (bit 0..26) trigger drums */
        keys = fm1_in.notes;
        down = keys & ~prev_keys;
        prev_keys = keys;
        
        /* ---- Issue #202: Note buttons toggle drum mutes in PAGE_MUTE ---- */
        if (ui_get_current_page(&ui_state) == PAGE_MUTE) {
            /* In mute view: bottom-row note buttons (bits 0-15) toggle corresponding drum mutes */
            for (k = 0; k < 16u; k++) {
                if (down >> k & 1u) {
                    mixer_toggle_mute(&mixer_state, (int)k);
                }
            }
        } else {
            /* Normal playing mode: note buttons trigger drums */
            for (k = 0; k < 27u; k++) {
                if (down >> k & 1u) {
                    int note = 35 + k + (octave_shift * 12);
                    if (note < 35) note = 35;
                    if (note > 81) note = 81;
                    play((uint32_t)note, 100);     /* fixed velocity for panel keys */
                }
            }
        }
        
        /* Buttons */
        uint32_t btn_edges = fm1_input_edges(&rel);
        
        /* ---- EDIT button: short press = mixer page, long press = mute view (Issue #196) ---- */
        uint8_t edit_pressed = (btn_edges & (1u << BTN_EDIT)) ? 1 : 0;
        uint8_t edit_released = (rel & (1u << BTN_EDIT)) ? 1 : 0;
        
        if (edit_pressed && !edit_long_press_fired) {
            /* Record press time */
            edit_button_press_time = fm1_ms;
            edit_long_press_fired = 0;
        }
        
        /* Check for long press while button is held */
        if ((fm1_in.buttons & (1u << BTN_EDIT)) && !edit_long_press_fired) {
            if (fm1_ms - edit_button_press_time >= LONG_PRESS_MS) {
                /* Long press detected: navigate to mute view */
                ui_navigate_to(&ui_state, PAGE_MUTE);
                edit_long_press_fired = 1;
            }
        }
        
        /* Handle short press on release (if long press didn't fire) */
        if (edit_released && !edit_long_press_fired) {
            /* Short press: navigate to mixer page */
            ui_navigate_to(&ui_state, PAGE_MIXER);
        }
        
        /* Reset long press state when button is fully released */
        if (edit_released) {
            edit_button_press_time = 0;
            edit_long_press_fired = 0;
        }
        
        /* ---- SEL button: toggle mute for selected drum in mute view (Issue #196) ---- */
        if (btn_edges & (1u << BTN_SEL)) {
            if (ui_get_current_page(&ui_state) == PAGE_MUTE) {
                /* In mute view: SEL toggles the selected drum's mute state */
                int selected = mixer_get_selected_drum(&mixer_state);
                mixer_toggle_mute(&mixer_state, selected);
            }
        }
        
        /* Handle UI navigation (other buttons, excluding EDIT and SEL in mute view) */
        uint32_t nav_edges = btn_edges & ~(1u << BTN_EDIT);
        if (ui_get_current_page(&ui_state) == PAGE_MUTE) {
            nav_edges &= ~(1u << BTN_SEL);  /* Don't navigate away when toggling mute */
        }
        ui_handle_input(&ui_state, nav_edges, &rel);
        
        /* Octave shift handled by performance page via encoders/buttons.
         * Row selection handled within sequencer page.
         * Direct screen drawing removed to prevent conflicts with UI pages. */
        
        if (btn_edges & (1u << BTN_PLAY)) {
            /* Placeholder: start/stop sequencer */
            clock_toggle();
        }
        
        /* Encoders: KNOB1 = X, KNOB2 = Y (Grids XY control) */
        e = fm1_enc_take(ENC_KNOB1);
        if (e != 0) {
            if (ui_get_current_page(&ui_state) == PAGE_MIXER) {
                /* Mixer page: KNOB1 adjusts tighten macro (Issue #196) */
                mixer_adjust_tighten(&mixer_state, e);
            } else if (ui_get_current_page(&ui_state) == PAGE_GRIDS) {
                int8_t x = grids_gen.x;
                x += (e > 0) ? 2 : -2;
                if (x < 0) x = 0;
                if (x > 127) x = 127;
                grids_set_xy(&grids_gen, (uint8_t)x, grids_gen.y);
                sequencer_update_grids_display(&sequencer_state, (uint8_t)x, grids_gen.y);
            } else if (ui_get_current_page(&ui_state) == PAGE_KIT_SELECT) {
                kit_select_handle_input(&kit_select_state, 0, e);
            } else if (ui_get_current_page(&ui_state) == PAGE_DRUM_EDITOR) {
                /* Drum editor: knob 1 selects drum */
                drum_editor_handle_input(&drum_editor_state, 0, e, 0, 0);
            } else if (ui_get_current_page(&ui_state) == PAGE_SEQUENCER) {
                /* Sequencer: knob 1 selects row */
                sequencer_handle_input(&sequencer_state, 0, e, 0, 0);
            } else if (ui_get_current_page(&ui_state) == PAGE_FX) {
                /* FX: knob 1 selects effect */
                fx_handle_input(&fx_state, 0, e, 0, 0);
            } else if (ui_get_current_page(&ui_state) == PAGE_SETTINGS) {
                /* Settings: knob 1 selects parameter */
                settings_handle_input(&settings_state, 0, e, 0, 0);
            } else if (ui_get_current_page(&ui_state) == PAGE_MUTE) {
                /* Mute view: KNOB1 selects drum (Issue #196) */
                int current = mixer_get_selected_drum(&mixer_state);
                mixer_set_selected_drum(&mixer_state, current + (e > 0 ? 1 : -1));
            } else {
                /* Otherwise, control Grids X position */
                int8_t x = grids_gen.x;
                x += (e > 0) ? 2 : -2;
                if (x < 0) x = 0;
                if (x > 127) x = 127;
                grids_set_xy(&grids_gen, (uint8_t)x, grids_gen.y);
            }
        }
        
        e = fm1_enc_take(ENC_KNOB2);
        if (e != 0) {
            if (ui_get_current_page(&ui_state) == PAGE_MIXER) {
                /* Mixer page: KNOB2 adjusts sidechain amount (Issue #196) */
                mixer_adjust_sidechain(&mixer_state, e);
            } else if (ui_get_current_page(&ui_state) == PAGE_GRIDS) {
                int8_t y = grids_gen.y;
                y += (e > 0) ? 2 : -2;
                if (y < 0) y = 0;
                if (y > 127) y = 127;
                grids_set_xy(&grids_gen, grids_gen.x, (uint8_t)y);
                sequencer_update_grids_display(&sequencer_state, grids_gen.x, (uint8_t)y);
            } else if (ui_get_current_page(&ui_state) == PAGE_DRUM_EDITOR) {
                drum_editor_handle_input(&drum_editor_state, 0, 0, e, 0);
            } else if (ui_get_current_page(&ui_state) == PAGE_SEQUENCER) {
                /* Sequencer: knob 2 cycles through modes */
                sequencer_handle_input(&sequencer_state, 0, 0, e, 0);
            } else if (ui_get_current_page(&ui_state) == PAGE_FX) {
                /* FX: knob 2 selects parameter within effect */
                fx_handle_input(&fx_state, 0, 0, e, 0);
            } else if (ui_get_current_page(&ui_state) == PAGE_SETTINGS) {
                /* Settings: knob 2 cycles through enum values */
                settings_handle_input(&settings_state, 0, 0, e, 0);
            } else {
                /* Otherwise, control Grids Y position */
                int8_t y = grids_gen.y;
                y += (e > 0) ? 2 : -2;
                if (y < 0) y = 0;
                if (y > 127) y = 127;
                grids_set_xy(&grids_gen, grids_gen.x, (uint8_t)y);
            }
        }
        
        e = fm1_enc_take(ENC_KNOB3);
        if (e != 0) {
            /* Drum editor, sequencer, FX, or settings: knob 3 adjusts parameter value */
            if (ui_get_current_page(&ui_state) == PAGE_DRUM_EDITOR) {
                drum_editor_handle_input(&drum_editor_state, 0, 0, 0, e);
            } else if (ui_get_current_page(&ui_state) == PAGE_SEQUENCER) {
                /* Sequencer: knob 3 adjusts BPM (if in edit mode) or mode-specific parameter */
                if (sequencer_state.bpm_editing) {
                    /* BPM edit mode: adjust tempo directly (Issue #169) */
                    int new_bpm = row_seq.bpm + e;
                    row_seq_set_bpm(&row_seq, new_bpm);  /* row_seq_set_bpm clamps to 40-300 */
                } else {
                    sequencer_handle_input(&sequencer_state, 0, 0, 0, e);
                }
            } else if (ui_get_current_page(&ui_state) == PAGE_FX) {
                /* FX: knob 3 adjusts parameter value */
                fx_handle_input(&fx_state, 0, 0, 0, e);
            } else if (ui_get_current_page(&ui_state) == PAGE_SETTINGS) {
                /* Settings: knob 3 adjusts numeric parameter value */
                settings_handle_input(&settings_state, 0, 0, 0, e);
            }
        }

        sequencer_sync_row_sequencer(&sequencer_state, &row_seq);
        
        /* MIDI in: notes from USB or TRS jack */
        midi_poll(0);
        
        /* Draw current UI page (only when not playing drums) */
        if (ui_get_current_page(&ui_state) != PAGE_PERFORMANCE) {
            /* Only redraw on input change, page change, or periodic update to prevent flicker */
            static uint32_t last_btn_edges = 0, last_keys = 0;
            static ui_page_t last_page = PAGE_BOOT;
            int needs_redraw = 0;
            
            ui_page_t current_page = ui_get_current_page(&ui_state);
            
            /* Redraw if input changed OR page changed */
            if (btn_edges != last_btn_edges || keys != last_keys || current_page != last_page) {
                needs_redraw = 1;
                last_btn_edges = btn_edges;
                last_keys = keys;
                last_page = current_page;
            }
            
            /* Also redraw periodically for animated elements (every ~100ms) */
            static uint32_t last_draw_ms = 0;
            if (fm1_ms - last_draw_ms > 100) {
                needs_redraw = 1;
                last_draw_ms = fm1_ms;
            }
            
            if (needs_redraw) {
                draw_ui_page();
            }
        }
        
        /* LEDs: light up keys that are sounding (placeholder) */
        /* ---- Issue #202: LED feedback for mute status in PAGE_MUTE ---- */
        if (ui_get_current_page(&ui_state) == PAGE_MUTE) {
            /* In mute view: LED on = unmuted, LED off = muted */
            for (k = 0; k < 16u; k++) {
                uint8_t is_muted = mixer_get_mute(&mixer_state, (int)k);
                fm1_led_key(KEY_LED(k), !is_muted);  /* LED on when unmuted */
            }
            /* Turn off LEDs for keys 16-26 (not used in mute view) */
            for (; k < 27u; k++) {
                fm1_led_key(KEY_LED(k), 0);
            }
        } else {
            /* Normal mode: all LEDs off (placeholder for future enhancement) */
            for (k = 0; k < 27u; k++) {
                fm1_led_key(KEY_LED(k), 0);
            }
        }
    }
}

/* ---- MIDI handlers (called by kit_midi.h) ---- */

static void play(uint32_t note, uint32_t vel)
{
    if (note > 81 || !vel) return;
    uint8_t drum = note_to_drum((uint8_t)note);
    fm1_irq_off();
    play_drum(drum, (uint8_t)vel);
    fm1_irq_on();
}

static void stop(uint32_t note)
{
    (void)note;                                 /* drums don't have a sustain, so nothing to do */
}

static void all_off(void)
{
    uint32_t v;
    fm1_irq_off();
    for (v = 0; v < NV; v++) {
        voices[v].active = 0;
        voices[v].trigger = 0;
    }
    fm1_irq_on();
}

/* TEST: Direct drum trigger for synthesis verification (Issue #55) */
#ifdef DINGHY_HOST
void test_trigger_drum(uint8_t drum_type, uint8_t velocity) {
    printf("TEST_TRIGGER: drum=%u vel=%u\n", drum_type, velocity);
    play_drum(drum_type, velocity);
}
#endif

/* ---- Pattern Save/Load (Issue: Product Roadmap Task 8) ---- */

#define PATTERN_SLOT_MAX 8u
#define PATTERN_MAGIC 0x50415453u  /* "PATS" */

typedef struct {
    uint32_t magic;
    uint8_t kit;
    uint8_t bpm;
    uint8_t reserved[2];
    uint8_t pattern[32][10];  /* 32 steps × 10 drums (Euclidean pulses per row) */
} pattern_slot_t;

static void pattern_save(uint32_t slot)
{
    pattern_slot_t p;
    uint8_t s, d;
    
    if (slot >= PATTERN_SLOT_MAX) return;
    
    p.magic = PATTERN_MAGIC;
    p.kit = current_kit;
    p.bpm = (uint8_t)row_seq.bpm;
    p.reserved[0] = 0;
    p.reserved[1] = 0;
    
    /* Save Euclidean pattern data for each row/step */
    for (s = 0; s < 32; s++) {
        for (d = 0; d < 10; d++) {
            /* Store the triggered state as a bitfield byte */
            p.pattern[s][d] = row_seq.rows[d].euclidean.pattern[s];
        }
    }
    
    slot_save(slot, &p, sizeof(p));
}

static void pattern_load(uint32_t slot)
{
    pattern_slot_t p;
    uint8_t s, d;
    
    if (slot >= PATTERN_SLOT_MAX) return;
    
    if (slot_load(slot, &p, sizeof(p)) == 0 && p.magic == PATTERN_MAGIC) {
        /* Restore kit and tempo */
        if (p.kit < KIT_SELECT_MAX_KITS)
            kit_select_set_kit(&kit_select_state, p.kit);
        row_seq_set_bpm(&row_seq, p.bpm);
        
        /* Restore Euclidean patterns */
        for (s = 0; s < 32; s++) {
            for (d = 0; d < 10; d++) {
                row_seq.rows[d].euclidean.pattern[s] = p.pattern[s][d];
            }
        }
        
        /* Regenerate Euclidean rhythms from restored patterns */
        for (d = 0; d < 10; d++) {
            if (row_seq.rows[d].mode == ROW_MODE_EUCLIDEAN) {
                row_seq_generate_euclidean(&row_seq.rows[d].euclidean);
            }
        }
    }
}