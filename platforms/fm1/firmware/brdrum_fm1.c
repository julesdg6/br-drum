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

/* DEBUG: Audio diagnostic counters (visible on PERFORMANCE page) */
uint32_t debug_call_count_ext = 0;
uint32_t debug_trigger_count_ext = 0;

/* DEBUG: Envelope tracing for Issue #52 */
static uint32_t debug_env_zero_count = 0;      /* Count of env=0 samples */
static uint32_t debug_env_nonzero_count = 0;   /* Count of env>0 samples */
static int32_t debug_first_sample_value = 0;   /* First non-zero sample value */
static uint32_t debug_first_sample_phase = 0;  /* env_phase when first sample occurred */

/* DEBUG: Envelope phase/value logging for detailed analysis */
uint32_t debug_env_phase_log[50] = {0};
int32_t debug_env_value_log[50] = {0};

/* Include implementations directly (build system only compiles one .c file) */
#include "grids.c"
#include "row_sequencer.c"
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
uint8_t current_pattern_slot = 0;  /* Current pattern save/load slot (Task 6 dashboard) */

#define KIT_ACOUSTIC 0
#define KIT_SYNTHESIS_START 1  /* All kits >= 1 use synthesis for now */

/* ---- the sound (runs in the audio ISR: keep it short, no flash, no screen) ---- */

static void play_drum(uint8_t type, uint8_t velocity);  /* forward declaration for app_audio */

#define NV 8u                                   /* voices (one per drum type, polyphony 1 each) */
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

/* Voice state: one per drum type, fixed allocation (no malloc) */
typedef struct {
    volatile uint32_t trigger;                 /* set by main loop when a note comes in */
    volatile uint8_t velocity;                 /* 0..127 */
    uint32_t phase;                            /* oscillator phase accumulator (for synthesis) */
    uint32_t env_phase;                        /* envelope counter */
    int32_t amp;                               /* current amplitude (Q15) */
    uint8_t active;                            /* voice is sounding */
    uint8_t type;                              /* which drum */
    
    /* Sample playback fields (for ACOUSTIC kit) */
    const int16_t* sample_data;                /* pointer to embedded sample array, 0 for synthesis */
    uint32_t sample_len;                       /* length of sample in frames */
    uint32_t sample_pos;                       /* current position in sample */
    
    /* Filter state for improved synthesis */
    lpf_t lpf;                                 /* Low-pass filter state */
} voice_t;

static voice_t voices[NV];                     /* static allocation, zeroed at boot */

/* Noise generator (for snare, hats, clap): a simple LFSR */
static uint32_t noise_reg = 0xACE1u;           /* seed (non-zero) */

static int32_t noise_next(void)
{
    /* 16-bit LFSR: taps at 16, 14, 13, 11 (polynomial x^16 + x^14 + x^13 + x^11 + 1) */
    uint32_t bit = ((noise_reg >> 0) ^ (noise_reg >> 2) ^ (noise_reg >> 3) ^ (noise_reg >> 5)) & 1u;
    noise_reg = (noise_reg >> 1) | (bit << 15);
    /* Scale to ~50% to leave headroom */
    return ((int32_t)((int16_t)noise_reg)) >> 1;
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

/* Current kit style (derived from current_kit) */
uint8_t current_kit_style = KIT_STYLE_808;  /* Non-static so ui_kit_select.c can update it */

/* Improved envelope with proper ADSR */
typedef struct {
    uint32_t attack_samples;   /* Attack time in samples */
    uint32_t decay_samples;    /* Decay time in samples */
    uint32_t sustain_level;    /* Sustain level (Q15) */
    uint32_t release_samples;  /* Release time in samples */
} adsr_t;

/* Calculate ADSR envelope value */
static int32_t adsr_envelope(uint32_t phase, const adsr_t* env) {
    if (phase < env->attack_samples) {
        /* Attack: linear ramp up */
        return (int32_t)((phase * 32767u) / env->attack_samples);
    } else if (phase < env->attack_samples + env->decay_samples) {
        /* Decay: ramp down to sustain level */
        uint32_t decay_phase = phase - env->attack_samples;
        int32_t start = 32767;
        int32_t end = env->sustain_level;
        return start + ((end - start) * (int32_t)decay_phase) / (int32_t)env->decay_samples;
    } else if (phase < env->attack_samples + env->decay_samples + env->release_samples) {
        /* Release: ramp down to zero */
        uint32_t release_phase = phase - env->attack_samples - env->decay_samples;
        return (int32_t)((env->sustain_level * (env->release_samples - release_phase)) / env->release_samples);
    }
    return 0;
}

/* Band-pass filter for snare and other filtered sounds */
typedef struct {
    int32_t state1;  /* Previous input */
    int32_t state2;  /* Previous output */
} bpf_t;

static int32_t bpf_process(bpf_t* f, int32_t input, uint16_t center_freq) {
    /* Simple resonant band-pass using two one-pole filters */
    int32_t lp = lpf_process((lpf_t*)&f->state2, input, center_freq);
    int32_t hp = input - lp;
    return (hp + lp) >> 1;  /* Simplified band-pass */
}

/* Improved kick synthesis: 808-style sine sweep with resonance */
static int32_t synth_kick_808(voice_t* voice, uint8_t velocity) {
    /* 808 kick: starts at ~60Hz, sweeps down to ~45Hz over 100ms */
    /* Use voice->env_phase as the counter (per-voice, not shared) */
    
    uint32_t freq_start = 60u;
    uint32_t freq_end = 45u;
    uint32_t sweep_duration = FS_LOCAL / 10u;  /* 100ms sweep */
    
    /* Calculate frequency based on env_phase (per-voice counter) */
    uint32_t freq;
    if (voice->env_phase < sweep_duration) {
        /* Sweep from start to end frequency */
        int32_t progress = (int32_t)(voice->env_phase * 32767u) / sweep_duration;
        /* Use signed arithmetic for frequency difference to avoid unsigned wraparound */
        int32_t freq_diff = (int32_t)freq_end - (int32_t)freq_start;  /* -15 for 60->45 Hz sweep */
        int32_t freq_change = (freq_diff * progress) >> 15;
        freq = (uint32_t)((int32_t)freq_start + freq_change);
    } else {
        freq = freq_end;
    }
    
    /* Phase accumulator with frequency */
    uint32_t freq_inc = (freq * 4294967296u) / FS_LOCAL;
    voice->phase += freq_inc;
    
    /* DEBUG: Print calculated frequency for first few samples */
    #ifdef DINGHY_HOST
    static uint32_t kick_debug_count = 0;
    if (kick_debug_count < 10) {
        printf("KICK_DEBUG[%u]: env_phase=%u freq=%u progress_calc=", 
               kick_debug_count, voice->env_phase, freq);
        if (voice->env_phase < sweep_duration) {
            int32_t p = (int32_t)(voice->env_phase * 32767u) / sweep_duration;
            printf("%d -> ", p);
        } else {
            printf("done -> ");
        }
        printf("freq_inc=%u phase=%u\n", freq_inc, voice->phase);
        kick_debug_count++;
    }
    #endif
    
    /* Generate sine wave - ensure it oscillates properly */
    int32_t sample = sine(voice->phase);
    
    /* Add click transient at attack (first 2ms) for punch */
    if (voice->env_phase < FS_LOCAL / 500u) {
        sample += noise_next() >> 2;  /* Slightly louder click */
    }
    
    /* Low-pass filter for warmth */
    sample = lpf_process(&voice->lpf, sample, 6000);
    
    /* Apply exponential decay envelope based on env_phase */
    int32_t envelope;
    uint32_t attack_samples = FS_LOCAL / 1000u;   /* 1ms attack */
    uint32_t decay_samples = FS_LOCAL / 2u;       /* 500ms decay */
    
    if (voice->env_phase < attack_samples) {
        /* Attack: linear ramp up */
        envelope = (int32_t)((voice->env_phase * 32767u) / attack_samples);
    } else if (voice->env_phase < attack_samples + decay_samples) {
        /* Decay: exponential-ish curve down */
        uint32_t decay_phase = voice->env_phase - attack_samples;
        /* Use quadratic decay for more natural sound */
        int32_t normalized = (int32_t)((decay_phase * 32767u) / decay_samples);
        envelope = 32767 - ((normalized * normalized) >> 15);
    } else {
        envelope = 0;  /* Done */
    }
    
    sample = (sample * envelope) >> 15;
    
    return sample;
}

/* 909-style kick: tighter, punchier with more attack transient */
static int32_t synth_kick_909(voice_t* voice, uint8_t velocity) {
    /* 909 kick: starts at ~70Hz, sweeps down to ~50Hz over 80ms (faster than 808) */
    uint32_t freq_start = 70u;
    uint32_t freq_end = 50u;
    uint32_t sweep_duration = FS_LOCAL / 12u;  /* ~80ms sweep (faster) */
    
    /* Calculate frequency based on envelope phase */
    uint32_t freq;
    if (voice->env_phase < sweep_duration) {
        int32_t progress = (int32_t)(voice->env_phase * 32767u) / sweep_duration;
        freq = freq_start + (((freq_end - freq_start) * progress) >> 15);
    } else {
        freq = freq_end;
    }
    
    /* Phase accumulator */
    uint32_t freq_inc = (freq * 4294967296u) / FS_LOCAL;
    voice->phase += freq_inc;
    
    /* Generate sine wave */
    int32_t sample = sine(voice->phase);
    
    /* Add stronger click transient for punch (first 1.5ms) */
    if (voice->env_phase < FS_LOCAL / 670u) {
        sample += noise_next() >> 2;  /* More noise for attack */
    }
    
    /* Band-pass filter for tighter character */
    sample = bpf_process((bpf_t*)&voice->lpf, sample, 12000);
    
    return sample;
}

/* 606-style kick: shorter, simpler, less saturated */
static int32_t synth_kick_606(voice_t* voice, uint8_t velocity) {
    /* 606 kick: starts at ~60Hz, sweeps to ~50Hz over 120ms (slower decay than 909) */
    uint32_t freq_start = 60u;
    uint32_t freq_end = 50u;
    uint32_t sweep_duration = FS_LOCAL / 8u;  /* ~120ms sweep */
    
    uint32_t freq;
    if (voice->env_phase < sweep_duration) {
        int32_t progress = (int32_t)(voice->env_phase * 32767u) / sweep_duration;
        freq = freq_start + (((freq_end - freq_start) * progress) >> 15);
    } else {
        freq = freq_end;
    }
    
    uint32_t freq_inc = (freq * 4294967296u) / FS_LOCAL;
    voice->phase += freq_inc;
    
    int32_t sample = sine(voice->phase);
    
    /* Minimal click transient */
    if (voice->env_phase < FS_LOCAL / 1000u) {
        sample += noise_next() >> 4;  /* Less noise than 808/909 */
    }
    
    /* Simple low-pass, less aggressive filtering */
    sample = lpf_process(&voice->lpf, sample, 7000);
    
    return sample;
}

/* Improved snare synthesis: 909-style with bandpass filtering */
static int32_t synth_snare_909(voice_t* voice, uint8_t velocity) {
    /* 909 snare: noise + tuned body (180Hz triangle) */
    uint32_t freq_inc = (180u * 4294967296u) / FS_LOCAL;
    voice->phase += freq_inc;
    int32_t body = triangle(voice->phase);
    
    /* Noise component */
    int32_t noise_comp = noise_next();
    
    /* Mix body and noise (60% noise, 40% body for 909 character) */
    int32_t mixed = ((noise_comp * 3) + (body * 2)) >> 2;
    
    /* Band-pass filter to tighten the sound */
    mixed = bpf_process((bpf_t*)&voice->lpf, mixed, 15000);
    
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
    
    /* Lighter filtering - 808 snares are less tight */
    mixed = lpf_process(&voice->lpf, mixed, 10000);
    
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
    
    /* Tight bandpass for sharper attack */
    mixed = bpf_process((bpf_t*)&voice->lpf, mixed, 18000);
    
    return mixed;
}

/* Improved hi-hat synthesis: HPF-filtered noise with proper envelope */
static int32_t synth_hat(voice_t* voice, uint8_t velocity, uint8_t closed) {
    /* Generate noise */
    int32_t raw_noise = noise_next();
    
    /* High-pass filter for metallic character */
    int32_t filtered = hpf_process(&voice->lpf, raw_noise, 25000);
    
    /* Add slight resonance by mixing in a bit of the original */
    int32_t sample = (filtered * 3 + raw_noise) >> 2;
    
    return sample;
}

/* Improved tom synthesis: pitch modulation during decay */
static int32_t synth_tom(voice_t* voice, uint8_t velocity, uint8_t tom_type) {
    /* Base frequencies for different toms */
    uint32_t base_freq;
    switch (tom_type) {
        case DRUM_TOM_LOW:  base_freq = 100u; break;
        case DRUM_TOM_MID:  base_freq = 150u; break;
        case DRUM_TOM_HIGH: base_freq = 200u; break;
        default:            base_freq = 150u; break;
    }
    
    /* Pitch drop during decay: start at base_freq, drop to 70% over 200ms */
    uint32_t pitch_drop_duration = FS_LOCAL / 5u;  /* 200ms */
    uint32_t freq;
    
    if (voice->env_phase < pitch_drop_duration) {
        /* Linear pitch drop from base_freq to 70% of base_freq */
        int32_t progress = (int32_t)(voice->env_phase * 32767u) / pitch_drop_duration;
        freq = base_freq - (((base_freq * 30u * progress) >> 15u) / 100u);
    } else {
        freq = (base_freq * 70u) / 100u;  /* Stay at 70% after drop */
    }
    
    /* Phase accumulator */
    uint32_t freq_inc = (freq * 4294967296u) / FS_LOCAL;
    voice->phase += freq_inc;
    
    /* Generate sine wave */
    int32_t sample = sine(voice->phase);
    
    /* Low-pass filter for warmth */
    sample = lpf_process(&voice->lpf, sample, 8000);
    
    return sample;
}

/* Improved clap synthesis: multiple noise bursts with bandpass filtering */
static int32_t synth_clap(voice_t* voice, uint8_t velocity) {
    /* Clap: 3-4 short noise bursts with slight timing offsets */
    int32_t noise_comp = noise_next();
    
    /* Create burst pattern: on for 5ms, off for 2ms, repeat */
    uint32_t burst_period = FS_LOCAL / 100u;  /* 10ms period */
    uint32_t burst_on = FS_LOCAL / 200u;      /* 5ms on */
    
    uint32_t phase_in_burst = voice->env_phase % burst_period;
    int32_t sample = (phase_in_burst < burst_on) ? noise_comp : 0;
    
    /* Band-pass filter for character */
    sample = bpf_process((bpf_t*)&voice->lpf, sample, 18000);
    
    return sample;
}

/* Improved rimshot synthesis: short click with bandpass filtering */
static int32_t synth_rim(voice_t* voice, uint8_t velocity) {
    /* Rimshot: very short, high-pitched click */
    uint32_t freq_inc = (400u * 4294967296u) / FS_LOCAL;
    voice->phase += freq_inc;
    
    int32_t square_component = square(voice->phase);
    int32_t noise_component = noise_next();
    
    /* Mix square and noise */
    int32_t sample = (square_component + noise_component) >> 1;
    
    /* Band-pass filter for tightness */
    sample = bpf_process((bpf_t*)&voice->lpf, sample, 20000);
    
    return sample;
}

/* Improved cowbell synthesis: two square waves with proper filtering */
static int32_t synth_cowbell(voice_t* voice, uint8_t velocity) {
    /* Cowbell: 540Hz + 800Hz squares (classic 808 cowbell) */
    uint32_t freq1_inc = (540u * 4294967296u) / FS_LOCAL;
    
    voice->phase += freq1_inc;
    int32_t square1 = square(voice->phase);
    
    /* Second oscillator at different frequency */
    uint32_t phase2 = voice->phase + 1073741824u;  /* Offset for 800Hz */
    int32_t square2 = square(phase2);
    
    /* Mix the two squares */
    int32_t sample = (square1 + square2) >> 1;
    
    /* Low-pass filter to soften the harsh squares */
    sample = lpf_process(&voice->lpf, sample, 10000);
    
    return sample;
}

/* Main synthesis dispatcher based on kit style */
static int32_t synth_drum(voice_t* voice, uint8_t velocity) {
    int32_t sample = 0;
    
    /* DEBUG: Trace which drum type is being synthesized (first call only) */
    static uint32_t debug_synth_traced = 0;
    if (!debug_synth_traced) {
        #ifdef DINGHY_HOST
        printf("SYNTH: type=%u kit_style=%u\n", voice->type, current_kit_style);
        #endif
        debug_synth_traced = 1;
    }
    
    switch (voice->type) {
        case DRUM_KICK:
            if (current_kit_style == KIT_STYLE_808) {
                sample = synth_kick_808(voice, velocity);
            } else if (current_kit_style == KIT_STYLE_909) {
                sample = synth_kick_909(voice, velocity);
            } else if (current_kit_style == KIT_STYLE_606) {
                sample = synth_kick_606(voice, velocity);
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
            sample = synth_hat(voice, velocity, 1);
            break;
            
        case DRUM_HAT_OPEN:
            sample = synth_hat(voice, velocity, 0);
            break;
            
        case DRUM_CLAP:
            sample = synth_clap(voice, velocity);
            break;
            
        case DRUM_TOM_LOW:
        case DRUM_TOM_MID:
        case DRUM_TOM_HIGH:
            sample = synth_tom(voice, velocity, voice->type);
            break;
            
        case DRUM_RIM:
            sample = synth_rim(voice, velocity);
            break;
            
        case DRUM_COWBELL:
            sample = synth_cowbell(voice, velocity);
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
            /* 808 kick: fast attack, long decay */
            env->attack_samples = FS_LOCAL / 1000u;   /* 1ms */
            env->decay_samples = FS_LOCAL / 2u;       /* 500ms */
            env->sustain_level = 0;
            env->release_samples = FS_LOCAL / 10u;    /* 100ms */
            break;
            
        case DRUM_SNARE:
            /* Snare: fast attack, medium decay */
            env->attack_samples = FS_LOCAL / 500u;    /* 2ms */
            env->decay_samples = FS_LOCAL / 5u;       /* 200ms */
            env->sustain_level = 0;
            env->release_samples = FS_LOCAL / 20u;    /* 50ms */
            break;
            
        case DRUM_HAT_CLOSED:
            /* Closed hat: very fast attack, short decay */
            env->attack_samples = FS_LOCAL / 2000u;   /* 0.5ms */
            env->decay_samples = FS_LOCAL / 50u;      /* 20ms */
            env->sustain_level = 0;
            env->release_samples = FS_LOCAL / 100u;   /* 10ms */
            break;
            
        case DRUM_HAT_OPEN:
            /* Open hat: fast attack, long decay */
            env->attack_samples = FS_LOCAL / 2000u;   /* 0.5ms */
            env->decay_samples = FS_LOCAL / 2u;       /* 500ms */
            env->sustain_level = 0;
            env->release_samples = FS_LOCAL / 10u;    /* 100ms */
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
            /* Rimshot: very fast attack, very short decay */
            env->attack_samples = FS_LOCAL / 2000u;   /* 0.5ms */
            env->decay_samples = FS_LOCAL / 100u;     /* 10ms */
            env->sustain_level = 0;
            env->release_samples = FS_LOCAL / 200u;   /* 5ms */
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
    
    /* Performance measurement: track ISR execution time */
    #ifdef DINGHY_HOST
    /* Use standard C library timing for host mode */
    #include <time.h>
    struct timespec perf_t0;
    clock_gettime(CLOCK_MONOTONIC, &perf_t0);
    static uint32_t perf_max_us = 0;
    static uint32_t perf_call_count = 0;
    static uint32_t perf_synth_calls = 0;
    #endif
    
    /* DEBUG: Track audio callback invocation and clock state */
    debug_call_count_ext++;
    
    /* Advance clock and sequencer FIRST (in audio time, not main loop time) */
    clock_audio(n);
    
    /* Only advance sequencer if transport is running */
    if (clk_run) {
        row_seq_tick(&row_seq, n);  /* Process exactly n samples in sync with audio */
        
        /* Trigger drums based on row sequencer output */
        for (uint8_t k = 0; k < 10u; k++) {
            if (row_seq_get_trigger(&row_seq, k)) {
                debug_trigger_count_ext++;
                uint8_t velocity = row_seq_get_accent(&row_seq, k) ? 127 : 100;
                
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
    
    for (v = 0; v < NV; v++) {
        voice_t *voice = &voices[v];
        
        /* Check if this voice was triggered */
        if (voice->trigger) {
            voice->trigger = 0;
            voice->active = 1;
            voice->phase = 0;
            voice->env_phase = 0;
            voice->amp = 32767;
            /* Reset sample playback position for new trigger */
            voice->sample_pos = 0;
            
            /* DEBUG: Log trigger event for Issue #52 */
            debug_trigger_count_ext++;
        }
        
        if (!voice->active)
            continue;
        
        /* Render n frames for this voice */
        for (i = 0; i < n; i++) {
            int32_t sample = 0;
            uint32_t freq_inc;
            
            /* DEBUG: Trace synthesis path selection (first call only) */
            static uint32_t debug_render_traced = 0;
            if (!debug_render_traced && voice->trigger == 0) {
                #ifdef DINGHY_HOST
                printf("RENDER: v=%u type=%u sample_data=%p active=%u kit=%u\n", 
                       v, voice->type, (void*)voice->sample_data, voice->active, current_kit);
                #endif
                debug_render_traced = 1;
            }
            
            /* Check if this voice should play a sample (ACOUSTIC kit) */
            if (voice->sample_data != 0 && voice->sample_pos < voice->sample_len) {
                /* Play from embedded sample array */
                sample = voice->sample_data[voice->sample_pos];
                voice->sample_pos++;
                
                /* Stop when sample ends */
                if (voice->sample_pos >= voice->sample_len) {
                    voice->active = 0;
                    break;
                }
            } else {
                /* Synthesis path: use improved synthesis functions (Issue #28) */
                sample = synth_drum(voice, voice->velocity);
                
                #ifdef DINGHY_HOST
                perf_synth_calls++;
                #endif
                
                /* Skip external envelope for kick - it handles its own internally */
                if (voice->type == DRUM_KICK) {
                    goto apply_velocity;  /* Kick already has envelope applied in synth function */
                }
            }
            
            /* Apply envelope using ADSR settings (for non-kick drums) */
            adsr_t env_settings;
            get_drum_envelope(voice->type, &env_settings);
            int32_t env = adsr_envelope(voice->env_phase, &env_settings);
            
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
            
            voice->env_phase++;
            
            /* Check if envelope is done */
            if (voice->env_phase >= FS_LOCAL / 2u) { /* 500 ms max, then stop */
                voice->active = 0;
                break;
            }
        }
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
        printf("PERF SUMMARY: %u calls, max %u µs, budget 2900 µs\n", 
               perf_call_count, perf_max_us);
        printf("SYNTH STATS: %u synthesis calls in last 1000 ISRs (%.1f per ISR)\n", 
               perf_synth_calls, (float)perf_synth_calls / 1000.0);
        perf_synth_calls = 0;  /* Reset for next interval */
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
    uint32_t v;
    
    /* Find a free voice of this type, or steal the oldest */
    for (v = 0; v < NV; v++) {
        if (voices[v].type == type && !voices[v].active) {
            voices[v].trigger = 1;
            voices[v].velocity = velocity;
            
            /* Set up sample playback for ACOUSTIC kit */
            if (current_kit == KIT_ACOUSTIC) {
                switch (type) {
                    case DRUM_KICK:
                        voices[v].sample_data = SAMPLE_KICK;
                        voices[v].sample_len = SAMPLE_KICK_LEN;
                        break;
                    case DRUM_SNARE:
                        voices[v].sample_data = SAMPLE_SNARE;
                        voices[v].sample_len = SAMPLE_SNARE_LEN;
                        break;
                    case DRUM_HAT_CLOSED:
                        voices[v].sample_data = SAMPLE_HIHAT_CLOSED;
                        voices[v].sample_len = SAMPLE_HIHAT_CLOSED_LEN;
                        break;
                    default:
                        /* Other drums use synthesis even in ACOUSTIC kit */
                        voices[v].sample_data = 0;
                        voices[v].sample_len = 0;
                        break;
                }
                voices[v].sample_pos = 0;
            } else {
                /* Synthesis kits: no sample data */
                voices[v].sample_data = 0;
                voices[v].sample_len = 0;
            }
            
            return;
        }
    }
    
    /* No free voice: steal voice 0 (simple strategy for now) */
    voices[0].type = type;
    voices[0].trigger = 1;
    voices[0].velocity = velocity;
    
    /* Set up sample playback for ACOUSTIC kit */
    if (current_kit == KIT_ACOUSTIC) {
        switch (type) {
            case DRUM_KICK:
                voices[0].sample_data = SAMPLE_KICK;
                voices[0].sample_len = SAMPLE_KICK_LEN;
                break;
            case DRUM_SNARE:
                voices[0].sample_data = SAMPLE_SNARE;
                voices[0].sample_len = SAMPLE_SNARE_LEN;
                break;
            case DRUM_HAT_CLOSED:
                voices[0].sample_data = SAMPLE_HIHAT_CLOSED;
                voices[0].sample_len = SAMPLE_HIHAT_CLOSED_LEN;
                break;
            default:
                voices[0].sample_data = 0;
                voices[0].sample_len = 0;
                break;
        }
        voices[0].sample_pos = 0;
    } else {
        voices[0].sample_data = 0;
        voices[0].sample_len = 0;
    }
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
    else if (note == 41 || note == 45 || note == 47 || note == 48 || note == 50) result = DRUM_TOM_LOW;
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
        
    case PAGE_FX:
        fx_draw(&fx_state);
        break;
        
    case PAGE_SETTINGS:
        settings_draw(&settings_state);
        break;
        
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
    
    /* Initialize color palette (GREEN theme) before any drawing */
    palette_set(0);
    
    /* Draw splash screen on boot */
    draw_splash();
    
    /* Initialize Grids pattern generator */
    grids_init(&grids_gen);
    
    /* Initialize row sequencer */
    row_seq_init(&row_seq, &grids_gen);
    
    /* Set up a simple demo pattern: kick on 1 and 3, snare on 2 and 4 */
    /* Use EUCLIDEAN mode for rows 0 (kick) and 1 (snare) */
    row_seq_set_mode(&row_seq, 0, ROW_MODE_EUCLIDEAN);  /* Kick row */
    row_seq_set_euclidean(&row_seq, 0, 4);               /* 4 pulses per 16 steps = every 4th step */
    row_seq_set_enabled(&row_seq, 0, 1);                 /* Enable kick row */
    
    row_seq_set_mode(&row_seq, 1, ROW_MODE_EUCLIDEAN);  /* Snare row */
    row_seq_set_euclidean(&row_seq, 1, 4);               /* Same rhythm */
    row_seq_set_enabled(&row_seq, 1, 1);                 /* Enable snare row */
    
    /* Set BPM to 120 for reasonable tempo */
    row_seq_set_bpm(&row_seq, 120);
    
    /* Initialize UI system */
    ui_init(&ui_state);
    
    /* Initialize UI pages */
    kit_select_init(&kit_select_state);
    drum_editor_init(&drum_editor_state);
    sequencer_init(&sequencer_state);
    fx_init(&fx_state);
    settings_init(&settings_state);
    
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
        
        for (k = 0; k < 27u; k++) {
            if (down >> k & 1u) {
                int note = 35 + k + (octave_shift * 12);
                if (note < 35) note = 35;
                if (note > 81) note = 81;
                uint8_t drum = note_to_drum((uint8_t)note);
                play_drum(drum, 100);          /* fixed velocity for panel keys */
            }
        }
        
        /* Buttons */
        uint32_t btn_edges = fm1_input_edges(&rel);
        
        /* Handle UI navigation */
        ui_handle_input(&ui_state, btn_edges, &rel);
        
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
            /* If on kit select page, use knob for scrolling */
            if (ui_get_current_page(&ui_state) == PAGE_KIT_SELECT) {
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
            /* If on drum editor, sequencer, FX, or settings page, use knob for parameter/mode selection */
            if (ui_get_current_page(&ui_state) == PAGE_DRUM_EDITOR) {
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
                /* Sequencer: knob 3 adjusts mode-specific parameter */
                sequencer_handle_input(&sequencer_state, 0, 0, 0, e);
            } else if (ui_get_current_page(&ui_state) == PAGE_FX) {
                /* FX: knob 3 adjusts parameter value */
                fx_handle_input(&fx_state, 0, 0, 0, e);
            } else if (ui_get_current_page(&ui_state) == PAGE_SETTINGS) {
                /* Settings: knob 3 adjusts numeric parameter value */
                settings_handle_input(&settings_state, 0, 0, 0, e);
            }
        }
        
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
        for (k = 0; k < 27u; k++) {
            fm1_led_key(KEY_LED(k), 0);        /* all off for now */
        }
    }
}

/* ---- MIDI handlers (called by kit_midi.h) ---- */

static void play(uint32_t note, uint32_t vel)
{
    if (note > 81 || !vel) return;
    uint8_t drum = note_to_drum((uint8_t)note);
    play_drum(drum, (uint8_t)vel);
}

static void stop(uint32_t note)
{
    (void)note;                                 /* drums don't have a sustain, so nothing to do */
}

static void all_off(void)
{
    uint32_t v;
    for (v = 0; v < NV; v++) {
        voices[v].active = 0;
        voices[v].trigger = 0;
    }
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
        current_kit = p.kit;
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