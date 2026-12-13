/**
 * BR-DRUM Enhanced Drum Synthesizer
 *
 * Fixed-point multi-layer drum voice inspired by ORBIT's drum_synth.c.
 * The legacy engines remain available; this module is opt-in.
 */

#ifndef BR_DRUM_SYNTH_H
#define BR_DRUM_SYNTH_H

#include <stdint.h>

typedef enum {
    BR_DRUM_SYNTH_WAVE_OFF = 0,
    BR_DRUM_SYNTH_WAVE_SINE,
    BR_DRUM_SYNTH_WAVE_TRIANGLE,
    BR_DRUM_SYNTH_WAVE_SQUARE,
    BR_DRUM_SYNTH_WAVE_FM,
    BR_DRUM_SYNTH_WAVE_BELL
} br_drum_synth_wave_t;

typedef enum {
    BR_DRUM_SYNTH_NOISE_OFF = 0,
    BR_DRUM_SYNTH_NOISE_WHITE,
    BR_DRUM_SYNTH_NOISE_METAL,
    BR_DRUM_SYNTH_NOISE_CYMBAL,
    BR_DRUM_SYNTH_NOISE_CHIP,
    BR_DRUM_SYNTH_NOISE_CLAP = 0x10
} br_drum_synth_noise_t;

typedef enum {
    BR_DRUM_SYNTH_FILTER_OFF = 0,
    BR_DRUM_SYNTH_FILTER_LOW_PASS,
    BR_DRUM_SYNTH_FILTER_BAND_PASS,
    BR_DRUM_SYNTH_FILTER_HIGH_PASS,
    BR_DRUM_SYNTH_FILTER_ALL = 4
} br_drum_synth_filter_t;

typedef struct {
    uint8_t wave;
    uint8_t noise;
    uint8_t pitch;
    int8_t pitch_bend;
    uint16_t tone_hold_ms;
    uint16_t tone_decay_ms;
    uint8_t tone_level;
    uint8_t partial_semitones;
    uint8_t partial_level;
    uint8_t click_level;
    uint8_t noise_level;
    uint16_t noise_hold_ms;
    uint16_t noise_decay_ms;
    uint8_t filter;
    uint8_t filter_cutoff;
    uint8_t filter_resonance;
    int8_t filter_envelope;
    uint8_t noise_high_pass;
    uint8_t drive;
    uint8_t crush_bits;
    uint8_t crush_hold;
    uint8_t level;
} br_drum_synth_sound_t;

typedef struct {
    br_drum_synth_sound_t sounds[10];
} br_drum_synth_kit_t;

typedef struct {
    const br_drum_synth_sound_t *sound;
    uint32_t phase;
    uint32_t phase_increment;
    uint32_t pitch_end_increment;
    uint32_t pitch_decay_samples;
    int32_t pitch_step;
    uint32_t partial_phase;
    uint32_t partial_increment;
    uint32_t mod_phase;
    uint32_t mod_increment;
    uint32_t metal_phase[6];
    uint32_t metal_increment[6];
    uint32_t sample_rate;
    uint32_t sample_counter;
    uint32_t hold_samples;
    uint32_t noise_hold_samples;
    int32_t tone_level;
    int32_t tone_step;
    int32_t noise_level;
    int32_t noise_step;
    int32_t click_level;
    int32_t filter_low;
    int32_t filter_band;
    int32_t noise_low_1;
    int32_t noise_low_2;
    int32_t held_sample;
    uint32_t crush_counter;
    uint32_t random_state;
    uint32_t chip_state;
    uint8_t active;
} br_drum_synth_voice_t;

void br_drum_synth_voice_init(br_drum_synth_voice_t *voice);

void br_drum_synth_voice_trigger(br_drum_synth_voice_t *voice,
                                 const br_drum_synth_sound_t *sound,
                                 uint8_t midi_note,
                                 uint8_t velocity,
                                 uint32_t sample_rate);

int16_t br_drum_synth_voice_next(br_drum_synth_voice_t *voice);

int br_drum_synth_voice_is_active(const br_drum_synth_voice_t *voice);

const br_drum_synth_kit_t *br_drum_synth_default_kit(void);

#endif
