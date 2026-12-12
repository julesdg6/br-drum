/* SPDX-License-Identifier: GPL-3.0-only */
#define main dinghy_host_main
#include "../platforms/fm1/firmware/brdrum_fm1.c"
#undef main

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "Failed at line %d: %s\n", __LINE__, #condition); \
        return 1; \
    } \
} while (0)

int main(void)
{
    int32_t out[512];
    static const uint8_t types[] = {
        DRUM_KICK, DRUM_SNARE, DRUM_HAT_CLOSED, DRUM_HAT_OPEN,
        DRUM_CLAP, DRUM_TOM_LOW, DRUM_TOM_MID, DRUM_TOM_HIGH,
        DRUM_RIM, DRUM_COWBELL
    };

    static const uint8_t notes[] = {35, 36, 38, 40, 42, 44, 46, 39, 41, 45, 48, 56, 37};
    int32_t reference[512], block_out[512];
    clk_run = 0;
    current_kit = KIT_SYNTHESIS_START;
    current_kit_style = KIT_STYLE_909;
    for (unsigned d = 0; d < sizeof(notes) / sizeof(notes[0]); d++) {
        memset(voices, 0, sizeof(voices));
        noise_reg = 0xACE1u;
        play(notes[d], 127);
        memset(reference, 0, sizeof(reference));
        for (unsigned i = 0; i < 256; i++)
            app_audio(&reference[2 * i], 1);
        CHECK(voices[0].env_phase == 256);

        memset(voices, 0, sizeof(voices));
        noise_reg = 0xACE1u;
        play(notes[d], 127);
        memset(block_out, 0, sizeof(block_out));
        app_audio(block_out, 256);
        int nonzero = 0;
        for (unsigned i = 0; i < 256; i++) {
            int32_t difference = block_out[2 * i] - reference[2 * i];
            CHECK(difference >= -2 && difference <= 2);
            CHECK(block_out[2 * i] == block_out[2 * i + 1]);
            if (i < FS_LOCAL / 200u)
                nonzero |= block_out[2 * i] != 0;
        }
        CHECK(nonzero);
    }

    for (uint8_t style = KIT_STYLE_808; style <= KIT_STYLE_GENERIC; style++) {
        current_kit_style = style;
        for (unsigned d = 0; d < sizeof(types) / sizeof(types[0]); d++) {
            memset(voices, 0, sizeof(voices));
            noise_reg = 0xACE1u;
            play_drum(types[d], 127);
            int nonzero = 0;
            for (unsigned block = 0; block < 5; block++) {
                memset(out, 0, sizeof(out));
                app_audio(out, 256);
                for (unsigned i = 0; i < 512; i++) {
                    CHECK(out[i] >= -32768 && out[i] <= 32767);
                    nonzero |= out[i] != 0;
                }
            }
            CHECK(nonzero);
            CHECK(voices[0].env_phase > 0);
        }
    }

    memset(voices, 0, sizeof(voices));
    current_kit_style = KIT_STYLE_808;
    for (unsigned d = 0; d < 4; d++)
        play_drum(types[d], 127);
    for (unsigned d = 0; d < 4; d++)
        CHECK(voices[d].trigger && voices[d].type == types[d]);
    memset(out, 0, sizeof(out));
    app_audio(out, 256);
    for (unsigned d = 0; d < 4; d++)
        CHECK(voices[d].active && voices[d].env_phase == 256);
    play_drum(DRUM_SNARE, 100);
    CHECK(voices[1].trigger);
    CHECK(!voices[4].trigger);
    app_audio(out, 0);
    CHECK(voices[1].trigger);
    memset(out, 0, sizeof(out));
    app_audio(out, 256);
    CHECK(voices[1].env_phase == 256);
    CHECK(voices[0].env_phase == 512);

    CHECK(NV == 6u);
    memset(voices, 0, sizeof(voices));
    for (unsigned d = 0; d < NV; d++)
        play_drum(types[d], 127);
    play_drum(types[0], 100);
    play_drum(types[6], 127);
    play_drum(types[7], 127);
    CHECK(voices[0].type == types[0] && voices[0].velocity == 100);
    CHECK(voices[1].type == types[6] && voices[2].type == types[7]);
    for (unsigned v = 0; v < NV; v++)
        CHECK(voices[v].trigger);
    memset(out, 0, sizeof(out));
    app_audio(out, 256);
    for (unsigned v = 0; v < NV; v++)
        CHECK(voices[v].active && voices[v].env_phase == 256);

    voices[4].active = 0;
    play_drum(types[8], 127);
    CHECK(voices[4].trigger && voices[4].type == types[8]);
    play_drum(types[9], 127);
    CHECK(voices[3].trigger && voices[3].type == types[9]);
    CHECK(voices[4].type == types[8]);

    memset(voices, 0, sizeof(voices));
    voice_sequence = UINT32_MAX - 2u;
    for (unsigned d = 0; d < NV; d++)
        play_drum(types[d], 127);
    play_drum(types[6], 127);
    CHECK(voices[0].trigger && voices[0].type == types[6]);
    CHECK(voices[1].type == types[1]);

    memset(voices, 0, sizeof(voices));
    current_kit = 1;
    current_kit_style = KIT_STYLE_808;
    clk_run = 0;
    noise_reg = 0xACE1u;
    play_drum(DRUM_KICK, 127);
    int32_t first_sample = 0;
    uint64_t early_energy = 0, late_energy = 0;
    for (unsigned block = 0; block < 90; block++) {
        memset(out, 0, sizeof(out));
        app_audio(out, 256);
        for (unsigned i = 0; i < 256; i++) {
            unsigned frame = block * 256 + i;
            int32_t sample = out[2 * i];
            CHECK(sample == out[2 * i + 1]);
            if (frame == 0)
                first_sample = sample;
            if (frame >= 4410 && frame < 6615)
                early_energy += (int64_t)sample * sample;
            if (frame >= 13230 && frame < 15435)
                late_energy += (int64_t)sample * sample;
        }
    }
    CHECK(first_sample > 1000 || first_sample < -1000);
    CHECK(early_energy > 4 * late_energy);
    CHECK(!voices[0].active);
    for (unsigned v = 1; v < NV; v++)
        CHECK(!voices[v].active && !voices[v].trigger);

    memset(voices, 0, sizeof(voices));
    voices[1].trigger = 123;
    (void)synth_snare_909(&voices[0], 127);
    CHECK(voices[1].trigger == 123);

    memset(voices, 0, sizeof(voices));
    current_kit_style = KIT_STYLE_909;
    play_drum(DRUM_KICK, 127);
    for (unsigned block = 0; block < 90; block++) {
        memset(out, 0, sizeof(out));
        app_audio(out, 256);
    }
    CHECK(!voices[0].active);

    memset(voices, 0, sizeof(voices));
    current_kit = KIT_ACOUSTIC;
    play_drum(DRUM_KICK, 127);
    CHECK(voices[0].sample_data == SAMPLE_KICK);
    memset(out, 0, sizeof(out));
    app_audio(out, 256);
    CHECK(voices[0].sample_pos > 0);

    puts("FM-1 firmware synthesis passed");
    return 0;
}
