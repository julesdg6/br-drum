/* SPDX-License-Identifier: GPL-3.0-only */

#include "drum_synth.h"

#include "oscillator.h"
#include <string.h>

#define Q15_ONE 32767
#define DEFAULT_SAMPLE_RATE 44100u

static const uint32_t SEMITONE_RATIO_Q16[12] = {
    65536, 69433, 73562, 77936, 82570, 87411,
    92507, 97991, 103826, 109986, 116541, 123471
};

static uint32_t phase_increment(uint8_t midi_note, uint32_t sample_rate)
{
    int32_t offset = (int32_t)midi_note - 69;
    uint64_t increment = 42852280u;

    while (offset >= 12) {
        increment <<= 1;
        offset -= 12;
    }
    while (offset <= -12) {
        increment >>= 1;
        offset += 12;
    }
    if (offset >= 0)
        increment = (increment * SEMITONE_RATIO_Q16[offset]) >> 16;
    else
        increment = (increment << 16) / SEMITONE_RATIO_Q16[-offset];

    increment = (increment * DEFAULT_SAMPLE_RATE) / sample_rate;
    return (uint32_t)increment;
}

static uint8_t clamp_midi_pitch(int32_t pitch)
{
    if (pitch < 0)
        return 0;
    if (pitch > 127)
        return 127;
    return (uint8_t)pitch;
}

static int32_t clamp_q15(int32_t value)
{
    if (value > 32767)
        return 32767;
    if (value < -32768)
        return -32768;
    return value;
}

static int32_t mul_q15(int32_t a, int32_t b)
{
    return (a * b) >> 15;
}

static uint32_t next_random(uint32_t *state)
{
    uint32_t x = *state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *state = x ? x : 0x6d2b79f5u;
    return *state;
}

static int32_t noise_sample(br_drum_synth_voice_t *voice)
{
    uint32_t i;
    int32_t sample;

    if ((voice->sound->noise & 0x0f) == BR_DRUM_SYNTH_NOISE_CHIP) {
        uint32_t bit = ((voice->chip_state >> 0) ^
                        (voice->chip_state >> 1)) & 1u;
        voice->chip_state = (voice->chip_state >> 1) | (bit << 14);
        return (voice->chip_state & 1u) ? 20000 : -20000;
    }
    if ((voice->sound->noise & 0x0f) == BR_DRUM_SYNTH_NOISE_WHITE)
        return (int32_t)(next_random(&voice->random_state) >> 17) - 16384;

    sample = 0;
    for (i = 0; i < 6; i++) {
        voice->metal_phase[i] += voice->metal_increment[i];
        sample += (voice->metal_phase[i] & 0x80000000u) ? 1 : -1;
    }
    sample *= 9600;
    if ((voice->sound->noise & 0x0f) == BR_DRUM_SYNTH_NOISE_CYMBAL)
        sample += (int32_t)(next_random(&voice->random_state) >> 18) - 8192;
    return sample;
}

static int32_t wave_sample(br_drum_synth_voice_t *voice, uint32_t phase)
{
    oscillator_t oscillator;

    switch (voice->sound->wave) {
    case BR_DRUM_SYNTH_WAVE_SINE:
        oscillator_init(&oscillator, OSC_SINE);
        break;
    case BR_DRUM_SYNTH_WAVE_TRIANGLE:
        oscillator_init(&oscillator, OSC_TRIANGLE);
        break;
    case BR_DRUM_SYNTH_WAVE_SQUARE:
    case BR_DRUM_SYNTH_WAVE_BELL:
        oscillator_init(&oscillator, OSC_SQUARE);
        break;
    default:
        return 0;
    }
    oscillator.phase = phase;
    return oscillator_next(&oscillator);
}

static int32_t drive_sample(int32_t sample, uint8_t drive)
{
    int32_t magnitude = sample < 0 ? -sample : sample;
    int32_t amount = 32768 + ((int32_t)drive << 7);

    if (magnitude > 24576)
        return sample < 0 ? -32767 : 32767;
    return clamp_q15(sample + ((sample * amount * (32767 - magnitude)) >> 30));
}

static void filter_update(br_drum_synth_voice_t *voice)
{
    int32_t cutoff = 512 + ((int32_t)voice->sound->filter_cutoff << 7);
    int32_t resonance = (int32_t)voice->sound->filter_resonance << 7;

    if (voice->sound->filter_envelope != 0) {
        int32_t envelope = voice->tone_level >> 8;
        cutoff += (envelope * voice->sound->filter_envelope) >> 7;
    }
    if (cutoff < 128)
        cutoff = 128;
    if (cutoff > 32767)
        cutoff = 32767;

    voice->filter_band += mul_q15(cutoff, voice->filter_low - voice->filter_band);
    voice->filter_low += mul_q15(cutoff, voice->filter_band - voice->filter_low);
    voice->filter_band -= mul_q15(resonance, voice->filter_band);
}

void br_drum_synth_voice_init(br_drum_synth_voice_t *voice)
{
    memset(voice, 0, sizeof(*voice));
}

void br_drum_synth_voice_trigger(br_drum_synth_voice_t *voice,
                                 const br_drum_synth_sound_t *sound,
                                 uint8_t midi_note,
                                 uint8_t velocity,
                                 uint32_t sample_rate)
{
    uint32_t i;
    uint32_t base_phase_increment;
    uint32_t tone_samples;
    uint32_t noise_samples;

    memset(voice, 0, sizeof(*voice));
    voice->sound = sound;
    voice->sample_rate = sample_rate ? sample_rate : DEFAULT_SAMPLE_RATE;
    voice->random_state = 0x9e3779b9u ^ ((uint32_t)midi_note * 2654435761u);
    voice->chip_state = 0x4001u;
    base_phase_increment = phase_increment(
        clamp_midi_pitch((int32_t)sound->pitch + midi_note - 36),
        voice->sample_rate);
    voice->pitch_end_increment = base_phase_increment;
    voice->phase_increment = phase_increment(
        clamp_midi_pitch((int32_t)sound->pitch + midi_note - 36 +
                         sound->pitch_bend),
        voice->sample_rate);
    voice->pitch_decay_samples =
        ((uint32_t)sound->tone_decay_ms * voice->sample_rate) / 1000u;
    if (voice->pitch_decay_samples > 0) {
        voice->pitch_step =
            ((int32_t)voice->pitch_end_increment -
             (int32_t)voice->phase_increment) /
            (int32_t)voice->pitch_decay_samples;
        if (voice->pitch_step == 0 &&
            voice->phase_increment != voice->pitch_end_increment)
            voice->pitch_step = voice->phase_increment <
                                        voice->pitch_end_increment ? 1 : -1;
    }
    voice->partial_increment = phase_increment(
        clamp_midi_pitch((int32_t)sound->pitch + midi_note - 36 +
                         sound->partial_semitones),
        voice->sample_rate);
    voice->mod_increment = base_phase_increment + (base_phase_increment >> 2);
    for (i = 0; i < 6; i++) {
        static const uint8_t offsets[6] = {0, 3, 5, 8, 9, 12};
        voice->metal_increment[i] = phase_increment(
            clamp_midi_pitch((int32_t)sound->pitch + midi_note - 36 +
                             offsets[i]),
            voice->sample_rate);
    }

    tone_samples = ((uint32_t)sound->tone_decay_ms * voice->sample_rate) / 1000u;
    noise_samples = ((uint32_t)sound->noise_decay_ms * voice->sample_rate) / 1000u;
    voice->hold_samples = ((uint32_t)sound->tone_hold_ms * voice->sample_rate) / 1000u;
    voice->noise_hold_samples = ((uint32_t)sound->noise_hold_ms * voice->sample_rate) / 1000u;
    voice->tone_level = (int32_t)sound->tone_level * velocity;
    voice->noise_level = (int32_t)sound->noise_level * velocity;
    voice->click_level = (int32_t)sound->click_level * velocity;
    voice->tone_step = tone_samples ? -(voice->tone_level / (int32_t)tone_samples) : -voice->tone_level;
    voice->noise_step = noise_samples ? -(voice->noise_level / (int32_t)noise_samples) : -voice->noise_level;
    if (voice->tone_level > 0 && voice->tone_step == 0)
        voice->tone_step = -1;
    if (voice->noise_level > 0 && voice->noise_step == 0)
        voice->noise_step = -1;
    voice->active = 1;
    filter_update(voice);
}

int16_t br_drum_synth_voice_next(br_drum_synth_voice_t *voice)
{
    const br_drum_synth_sound_t *sound;
    int32_t tone = 0;
    int32_t noise = 0;
    int32_t output;

    if (!voice || !voice->active || !voice->sound)
        return 0;
    sound = voice->sound;

    if (sound->wave != BR_DRUM_SYNTH_WAVE_OFF) {
        tone = wave_sample(voice, voice->phase);
        if (sound->wave == BR_DRUM_SYNTH_WAVE_FM) {
            tone = wave_sample(voice, voice->phase +
                               (uint32_t)(wave_sample(voice, voice->mod_phase) *
                                          (voice->tone_level >> 1)));
            voice->mod_phase += voice->mod_increment;
        } else if (sound->wave == BR_DRUM_SYNTH_WAVE_BELL) {
            tone += wave_sample(voice, voice->partial_phase);
        }
        voice->phase += voice->phase_increment;
        voice->partial_phase += voice->partial_increment;
        tone = mul_q15(tone, voice->tone_level);
        if (sound->partial_semitones)
            tone += mul_q15(wave_sample(voice, voice->partial_phase),
                            mul_q15(voice->tone_level, sound->partial_level * 258));
    }

    if (sound->noise & 0x0f) {
        noise = noise_sample(voice);
        if (sound->noise_high_pass) {
            int32_t coefficient = 256 + ((int32_t)sound->noise_high_pass << 7);
            voice->noise_low_1 += mul_q15(coefficient, noise - voice->noise_low_1);
            voice->noise_low_2 += mul_q15(coefficient,
                                          voice->noise_low_1 - voice->noise_low_2);
            noise -= voice->noise_low_2;
        }
        noise = mul_q15(noise, voice->noise_level);
        if (sound->noise & BR_DRUM_SYNTH_NOISE_CLAP)
            noise += (voice->sample_counter % 420u < 96u) ? noise : 0;
    }
    if (voice->click_level > 0) {
        int32_t click = (int32_t)(next_random(&voice->random_state) >> 17) - 16384;
        int32_t click_step = voice->click_level >> 5;
        if (click_step == 0)
            click_step = 1;
        voice->click_level -= click_step;
        noise += mul_q15(click, voice->click_level);
    }

    if ((sound->filter & 3u) != BR_DRUM_SYNTH_FILTER_OFF) {
        filter_update(voice);
        output = (sound->filter & BR_DRUM_SYNTH_FILTER_ALL) ? tone + noise : noise;
        if ((sound->filter & 3u) == BR_DRUM_SYNTH_FILTER_LOW_PASS)
            output = voice->filter_low;
        else if ((sound->filter & 3u) == BR_DRUM_SYNTH_FILTER_BAND_PASS)
            output = voice->filter_band;
        else if ((sound->filter & 3u) == BR_DRUM_SYNTH_FILTER_HIGH_PASS)
            output -= voice->filter_low;
        if (!(sound->filter & BR_DRUM_SYNTH_FILTER_ALL))
            output += tone;
    } else {
        output = tone + noise;
    }

    if (sound->drive)
        output = drive_sample(output, sound->drive);
    if (sound->crush_bits) {
        if (voice->crush_counter == 0) {
            uint8_t bits = sound->crush_bits > 12 ? 12 : sound->crush_bits;
            voice->held_sample = (output >> bits) << bits;
            voice->crush_counter = sound->crush_hold ? sound->crush_hold : 1;
        } else {
            voice->crush_counter--;
        }
        output = voice->held_sample;
    }
    output = mul_q15(clamp_q15(output), sound->level * 258);

    if (voice->hold_samples > 0)
        voice->hold_samples--;
    else if (voice->tone_level > 0)
        voice->tone_level += voice->tone_step;
    if (voice->noise_hold_samples > 0)
        voice->noise_hold_samples--;
    else if (voice->noise_level > 0)
        voice->noise_level += voice->noise_step;
    if (voice->tone_level < 0)
        voice->tone_level = 0;
    if (voice->noise_level < 0)
        voice->noise_level = 0;
    voice->sample_counter++;
    if (voice->sample_counter < voice->pitch_decay_samples &&
        voice->phase_increment != voice->pitch_end_increment) {
        int32_t next_increment = (int32_t)voice->phase_increment +
                                 voice->pitch_step;
        if ((voice->pitch_step > 0 &&
             next_increment > (int32_t)voice->pitch_end_increment) ||
            (voice->pitch_step < 0 &&
             next_increment < (int32_t)voice->pitch_end_increment))
            next_increment = (int32_t)voice->pitch_end_increment;
        voice->phase_increment = (uint32_t)next_increment;
    } else {
        voice->phase_increment = voice->pitch_end_increment;
    }
    if (voice->tone_level == 0 && voice->noise_level == 0 && voice->click_level < 8)
        voice->active = 0;
    return (int16_t)clamp_q15(output);
}

int br_drum_synth_voice_is_active(const br_drum_synth_voice_t *voice)
{
    return voice && voice->active;
}

static const br_drum_synth_kit_t DEFAULT_KIT = {{
    {BR_DRUM_SYNTH_WAVE_SINE, BR_DRUM_SYNTH_NOISE_OFF, 36, 24, 2, 420, 127, 12, 38, 42, 0, 0, 0, BR_DRUM_SYNTH_FILTER_LOW_PASS, 52, 16, 20, 0, 18, 0, 0, 127},
    {BR_DRUM_SYNTH_WAVE_TRIANGLE, BR_DRUM_SYNTH_NOISE_WHITE, 40, 12, 1, 260, 100, 7, 30, 42, 82, 0, 180, BR_DRUM_SYNTH_FILTER_BAND_PASS | BR_DRUM_SYNTH_FILTER_ALL, 66, 12, 12, 42, 8, 0, 0, 110},
    {BR_DRUM_SYNTH_WAVE_OFF, BR_DRUM_SYNTH_NOISE_CLAP, 60, 0, 0, 80, 0, 0, 0, 72, 92, 0, 240, BR_DRUM_SYNTH_FILTER_BAND_PASS, 72, 8, 0, 48, 4, 0, 0, 108},
    {BR_DRUM_SYNTH_WAVE_OFF, BR_DRUM_SYNTH_NOISE_METAL, 75, 0, 0, 90, 0, 0, 0, 58, 88, 0, 120, BR_DRUM_SYNTH_FILTER_HIGH_PASS, 84, 8, 0, 72, 3, 0, 0, 105},
    {BR_DRUM_SYNTH_WAVE_OFF, BR_DRUM_SYNTH_NOISE_METAL, 75, 0, 0, 420, 0, 0, 0, 44, 80, 0, 260, BR_DRUM_SYNTH_FILTER_HIGH_PASS, 88, 10, 0, 72, 2, 0, 0, 105},
    {BR_DRUM_SYNTH_WAVE_SINE, BR_DRUM_SYNTH_NOISE_OFF, 48, 18, 2, 280, 105, 12, 24, 20, 0, 0, 0, BR_DRUM_SYNTH_FILTER_LOW_PASS, 58, 12, 12, 0, 8, 0, 0, 112},
    {BR_DRUM_SYNTH_WAVE_SINE, BR_DRUM_SYNTH_NOISE_OFF, 55, 18, 2, 240, 105, 12, 24, 20, 0, 0, 0, BR_DRUM_SYNTH_FILTER_LOW_PASS, 60, 12, 12, 0, 8, 0, 0, 112},
    {BR_DRUM_SYNTH_WAVE_SINE, BR_DRUM_SYNTH_NOISE_OFF, 62, 18, 2, 210, 105, 12, 24, 20, 0, 0, 0, BR_DRUM_SYNTH_FILTER_LOW_PASS, 62, 12, 12, 0, 8, 0, 0, 112},
    {BR_DRUM_SYNTH_WAVE_BELL, BR_DRUM_SYNTH_NOISE_WHITE, 59, 0, 0, 170, 80, 19, 42, 28, 54, 0, 140, BR_DRUM_SYNTH_FILTER_BAND_PASS | BR_DRUM_SYNTH_FILTER_ALL, 73, 10, 0, 36, 6, 0, 0, 104},
    {BR_DRUM_SYNTH_WAVE_SQUARE, BR_DRUM_SYNTH_NOISE_METAL, 69, 0, 0, 150, 70, 7, 32, 32, 40, 0, 120, BR_DRUM_SYNTH_FILTER_BAND_PASS | BR_DRUM_SYNTH_FILTER_ALL, 70, 14, 0, 40, 5, 0, 0, 104}
}};

const br_drum_synth_kit_t *br_drum_synth_default_kit(void)
{
    return &DEFAULT_KIT;
}
