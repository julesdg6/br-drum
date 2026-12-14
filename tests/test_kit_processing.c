#include <stdint.h>
#include <stdio.h>

#include "../core/dsp/kit_processing.h"

static int failures;

#define CHECK(condition, message) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL: %s\n", message); \
        failures++; \
    } \
} while (0)

static void test_presets(void)
{
    const br_drum_kit_processing_config_t *studio =
        br_drum_kit_processing_preset(BR_DRUM_KIT_STYLE_STUDIO);
    const br_drum_kit_processing_config_t *dusty =
        br_drum_kit_processing_preset(BR_DRUM_KIT_STYLE_DUSTY);

    CHECK(studio->crush_bits == 16 && studio->drive == 0,
          "studio preset is transparent");
    CHECK(dusty->crush_bits == 8 && dusty->crush_snh > 0 && dusty->drive > 0,
          "dusty preset combines crush, sample-and-hold, and drive");
    CHECK(br_drum_kit_processing_preset(BR_DRUM_KIT_STYLE_COUNT)->crush_bits == 16,
          "invalid preset falls back to studio");
}

static void test_processing(void)
{
    br_drum_kit_processing_state_t state;
    br_drum_kit_processing_config_t config = {8, 0, 0, 0, "TEST"};
    int32_t crushed;

    br_drum_kit_processing_init(&state);
    crushed = br_drum_kit_processing_apply(&state, &config, 12345);
    CHECK(crushed % 256 == 0, "8-bit crush quantizes the sample");

    config.crush_bits = 16;
    config.crush_snh = 32;
    br_drum_kit_processing_init(&state);
    CHECK(br_drum_kit_processing_apply(&state, &config, 1000) ==
              br_drum_kit_processing_apply(&state, &config, 3000),
          "sample-and-hold repeats samples during its hold period");

    config.crush_snh = 0;
    config.drive = 127;
    br_drum_kit_processing_init(&state);
    CHECK(br_drum_kit_processing_apply(&state, &config, 32767) <= 32767,
          "maximum drive remains within output range");
}

int main(void)
{
    test_presets();
    test_processing();
    if (failures != 0)
        return 1;
    puts("All kit processing tests passed.");
    return 0;
}
