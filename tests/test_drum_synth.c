#include <stdint.h>
#include <stdio.h>

#include "../core/dsp/drum_synth.h"

static int failures;

#define CHECK(condition, message) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL: %s\n", message); \
        failures++; \
    } \
} while (0)

static void test_default_kit(void)
{
    const br_drum_synth_kit_t *kit = br_drum_synth_default_kit();

    CHECK(kit != NULL, "default kit is available");
    CHECK(kit->sounds[0].wave == BR_DRUM_SYNTH_WAVE_SINE,
          "default kick has a tone layer");
    CHECK(kit->sounds[1].noise == BR_DRUM_SYNTH_NOISE_WHITE,
          "default snare has a noise layer");
    CHECK(kit->sounds[3].noise == BR_DRUM_SYNTH_NOISE_METAL,
          "default closed hat has metal noise");
}

static void test_voice_layers(void)
{
    br_drum_synth_voice_t voice;
    const br_drum_synth_sound_t *kick =
        &br_drum_synth_default_kit()->sounds[0];
    int32_t peak = 0;
    int samples = 0;

    br_drum_synth_voice_init(&voice);
    br_drum_synth_voice_trigger(&voice, kick, 36, 127, 44100);
    CHECK(br_drum_synth_voice_is_active(&voice), "trigger activates voice");

    while (br_drum_synth_voice_is_active(&voice) && samples < 44100) {
        int32_t sample = br_drum_synth_voice_next(&voice);
        int32_t magnitude = sample < 0 ? -sample : sample;
        if (magnitude > peak)
            peak = magnitude;
        samples++;
    }

    CHECK(peak > 100, "kick produces audible output");
    CHECK(samples > 1000, "kick envelope has a useful duration");
    CHECK(!br_drum_synth_voice_is_active(&voice), "voice eventually finishes");
}

static void test_noise_voice(void)
{
    br_drum_synth_voice_t voice;
    const br_drum_synth_sound_t *hat =
        &br_drum_synth_default_kit()->sounds[3];
    int32_t first = 0;
    int32_t different = 0;

    br_drum_synth_voice_init(&voice);
    br_drum_synth_voice_trigger(&voice, hat, 42, 127, 44100);
    first = br_drum_synth_voice_next(&voice);
    for (int i = 0; i < 32; i++) {
        if (br_drum_synth_voice_next(&voice) != first)
            different = 1;
    }
    CHECK(different, "metal noise evolves between samples");
}

int main(void)
{
    test_default_kit();
    test_voice_layers();
    test_noise_voice();

    if (failures != 0)
        return 1;
    puts("All drum synth tests passed.");
    return 0;
}
