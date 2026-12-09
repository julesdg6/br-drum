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
uint8_t current_kit = 0;  /* Start with ACOUSTIC kit */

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
    
    /* Advance clock and sequencer FIRST (in audio time, not main loop time) */
    clock_audio(n);
    
    /* Only advance sequencer and trigger drums if transport is running */
    if (clk_run) {
        row_seq_tick(&row_seq, n);  /* Process exactly n samples in sync with audio */
        
        /* Trigger drums based on row sequencer output */
        for (uint8_t k = 0; k < 10u; k++) {
            if (row_seq_get_trigger(&row_seq, k)) {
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
    } else {
        /* Transport stopped: silence all voices immediately */
        for (v = 0; v < NV; v++) {
            voices[v].active = 0;
            voices[v].trigger = 0;
        }
    }
    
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
        }
        
        if (!voice->active)
            continue;
        
        /* Render n frames for this voice */
        for (i = 0; i < n; i++) {
            int32_t sample = 0;
            uint32_t freq_inc;
            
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
                /* Synthesis path: frequency and envelope depend on drum type */
                switch (voice->type) {
            case DRUM_KICK:
                /* Improved kick: sine sweep + click transient + LPF for body */
                freq_inc = 150u * 4294967296u / FS_LOCAL;
                if (voice->env_phase > FS_LOCAL / 10u) {
                    freq_inc = 50u * 4294967296u / FS_LOCAL;
                }
                voice->phase += freq_inc;
                sample = sine(voice->phase);
                
                /* Add click transient at attack (first 5ms) */
                if (voice->env_phase < FS_LOCAL / 200u) {
                    sample += noise_next() >> 2;
                }
                
                /* Low-pass filter for warmth/body */
                sample = lpf_process(&voice->lpf, sample, 8000);
                break;
                
            case DRUM_SNARE: {
                /* Improved snare: band-passed noise + tuned body */
                freq_inc = 180u * 4294967296u / FS_LOCAL;
                voice->phase += freq_inc;
                
                /* Body tone (triangle) filtered to remove harshness */
                int32_t body = triangle(voice->phase);
                body = lpf_process(&voice->lpf, body, 12000);
                
                /* Noise component with some filtering */
                int32_t noise_comp = noise_next();
                noise_comp = (noise_comp * 3) >> 2;  /* Reduce noise level slightly */
                
                sample = (body + noise_comp) >> 1;
                break;
            }
                
            case DRUM_HAT_CLOSED:
            case DRUM_HAT_OPEN: {
                /* Improved hats: high-passed noise for metallic character */
                int32_t raw_noise = noise_next();
                sample = hpf_process(&voice->lpf, raw_noise, 20000);
                
                /* Add slight resonance by mixing in a bit of the original */
                sample = (sample * 3 + raw_noise) >> 2;
                break;
            }
                
            case DRUM_CLAP:
                /* Band-passed noise bursts (just noise for now) */
                sample = noise_next();
                break;
                
            case DRUM_TOM_LOW:
            case DRUM_TOM_MID:
            case DRUM_TOM_HIGH:
                /* Sine with pitch drop */
                freq_inc = (voice->type == DRUM_TOM_LOW ? 100u : voice->type == DRUM_TOM_MID ? 150u : 200u) * 4294967296u / FS_LOCAL;
                voice->phase += freq_inc;
                sample = sine(voice->phase);
                break;
                
            case DRUM_RIM:
                /* 400 Hz square + noise */
                freq_inc = 400u * 4294967296u / FS_LOCAL;
                voice->phase += freq_inc;
                sample = (square(voice->phase) + noise_next()) >> 1;
                break;
                
            case DRUM_COWBELL:
                /* 540 + 800 Hz squares */
                freq_inc = 540u * 4294967296u / FS_LOCAL;
                voice->phase += freq_inc;
                sample = (square(voice->phase) + square(voice->phase + 1073741824u)) >> 1; /* 800 Hz is ~1.48x 540 Hz */
                break;
                
            default:
                sample = 0;
                break;
            } /* end else (synthesis path) */
            }
            
            /* Apply envelope */
            uint32_t decay_samples = FS_LOCAL / 10u; /* default 100 ms decay */
            if (voice->type == DRUM_HAT_CLOSED || voice->type == DRUM_RIM) {
                decay_samples = FS_LOCAL / 50u;       /* 20 ms */
            } else if (voice->type == DRUM_HAT_OPEN) {
                decay_samples = FS_LOCAL / 4u;        /* 250 ms */
            }
            
            int32_t env = envelope(voice->env_phase, voice->type, decay_samples);
            sample = (sample * env) >> 15;
            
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
    if (note == 35 || note == 36) return DRUM_KICK;
    if (note == 38 || note == 40) return DRUM_SNARE;
    if (note == 42 || note == 44) return DRUM_HAT_CLOSED;
    if (note == 46) return DRUM_HAT_OPEN;
    if (note == 39) return DRUM_CLAP;
    if (note == 41 || note == 45 || note == 47 || note == 48 || note == 50) return DRUM_TOM_LOW;
    if (note == 43 || note == 46) return DRUM_TOM_MID;
    if (note == 51 || note == 53) return DRUM_TOM_HIGH;
    if (note == 37) return DRUM_RIM;
    if (note == 56) return DRUM_COWBELL;
    return DRUM_KICK;                           /* default */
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