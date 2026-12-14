/* SPDX-License-Identifier: GPL-3.0-only */
/**
 * BR-DRUM FM-1 Mixer Controls Implementation - Issue #196
 * 
 * Fixed-point Q15 arithmetic throughout (no FPU on FM-1).
 * No dynamic allocation in audio path.
 */

#include "mixer.h"
#include <stddef.h>

/* Manual memset replacement for FM-1 toolchain (no <string.h>) */
static void mixer_memset(uint8_t* dest, uint8_t value, size_t count) {
    for (size_t i = 0; i < count; i++) {
        dest[i] = value;
    }
}

/* Tighten factor lookup table (0-127 -> Q15 envelope scale)
 * Maps tighten amount to envelope duration multiplier.
 * At 0: 32768 (1.0, no change)
 * At 127: ~16384 (0.5, half duration = maximum tightening)
 * 
 * Formula: factor = 32768 - (tighten * 128)
 * This gives a linear ramp from 32768 down to 16640 at tighten=127
 */
static const int32_t tighten_factor_table[128] = {
    32768, 32640, 32512, 32384, 32256, 32128, 32000, 31872,
    31744, 31616, 31488, 31360, 31232, 31104, 30976, 30848,
    30720, 30592, 30464, 30336, 30208, 30080, 29952, 29824,
    29696, 29568, 29440, 29312, 29184, 29056, 28928, 28800,
    28672, 28544, 28416, 28288, 28160, 28032, 27904, 27776,
    27648, 27520, 27392, 27264, 27136, 27008, 26880, 26752,
    26624, 26496, 26368, 26240, 26112, 25984, 25856, 25728,
    25600, 25472, 25344, 25216, 25088, 24960, 24832, 24704,
    24576, 24448, 24320, 24192, 24064, 23936, 23808, 23680,
    23552, 23424, 23296, 23168, 23040, 22912, 22784, 22656,
    22528, 22400, 22272, 22144, 22016, 21888, 21760, 21632,
    21504, 21376, 21248, 21120, 20992, 20864, 20736, 20608,
    20480, 20352, 20224, 20096, 19968, 19840, 19712, 19584,
    19456, 19328, 19200, 19072, 18944, 18816, 18688, 18560,
    18432, 18304, 18176, 18048, 17920, 17792, 17664, 17536,
    17408, 17280, 17152, 17024, 16896, 16768, 16640, 16512
};

/* Sidechain duck gain lookup table (0-127 -> Q15 gain)
 * Maps sidechain amount to gain reduction when kick is active.
 * At 0: 32768 (1.0, no ducking)
 * At 127: ~6606 (0.2, heavy ducking = -14 dB)
 * 
 * Formula: gain = 32768 - (sidechain * 206)
 * This gives approximately -14 dB at maximum sidechain
 */
static const int32_t sidechain_duck_table[128] = {
    32768, 32562, 32356, 32150, 31944, 31738, 31532, 31326,
    31120, 30914, 30708, 30502, 30296, 30090, 29884, 29678,
    29472, 29266, 29060, 28854, 28648, 28442, 28236, 28030,
    27824, 27618, 27412, 27206, 27000, 26794, 26588, 26382,
    26176, 25970, 25764, 25558, 25352, 25146, 24940, 24734,
    24528, 24322, 24116, 23910, 23704, 23498, 23292, 23086,
    22880, 22674, 22468, 22262, 22056, 21850, 21644, 21438,
    21232, 21026, 20820, 20614, 20408, 20202, 19996, 19790,
    19584, 19378, 19172, 18966, 18760, 18554, 18348, 18142,
    17936, 17730, 17524, 17318, 17112, 16906, 16700, 16494,
    16288, 16082, 15876, 15670, 15464, 15258, 15052, 14846,
    14640, 14434, 14228, 14022, 13816, 13610, 13404, 13198,
    12992, 12786, 12580, 12374, 12168, 11962, 11756, 11550,
    11344, 11138, 10932, 10726, 10520, 10314, 10108,  9902,
     9696,  9490,  9284,  9078,  8872,  8666,  8460,  8254,
     8048,  7842,  7636,  7430,  7224,  7018,  6812,  6606
};

void mixer_init(mixer_state_t* state) {
    if (!state) return;
    
    /* Initialize macro controls to neutral (no effect) */
    state->tighten_amount = 0;
    state->sidechain_amount = 0;
    
    /* Initialize all drums as unmuted */
    mixer_memset(state->drum_mute, 0, sizeof(state->drum_mute));
    
    /* Initialize UI state */
    state->selected_drum = 0;
}

void mixer_set_tighten(mixer_state_t* state, int value) {
    if (!state) return;
    
    /* Clamp to valid range */
    if (value < MIXER_PARAM_MIN) {
        value = MIXER_PARAM_MIN;
    } else if (value > MIXER_PARAM_MAX) {
        value = MIXER_PARAM_MAX;
    }
    
    state->tighten_amount = (uint8_t)value;
}

void mixer_adjust_tighten(mixer_state_t* state, int delta) {
    if (!state) return;
    
    /* Use signed arithmetic to handle negative deltas */
    int new_value = (int)state->tighten_amount + delta;
    mixer_set_tighten(state, new_value);
}

uint8_t mixer_get_tighten(const mixer_state_t* state) {
    if (!state) return 0;
    return state->tighten_amount;
}

void mixer_set_sidechain(mixer_state_t* state, int value) {
    if (!state) return;
    
    /* Clamp to valid range */
    if (value < MIXER_PARAM_MIN) {
        value = MIXER_PARAM_MIN;
    } else if (value > MIXER_PARAM_MAX) {
        value = MIXER_PARAM_MAX;
    }
    
    state->sidechain_amount = (uint8_t)value;
}

void mixer_adjust_sidechain(mixer_state_t* state, int delta) {
    if (!state) return;
    
    /* Use signed arithmetic to handle negative deltas */
    int new_value = (int)state->sidechain_amount + delta;
    mixer_set_sidechain(state, new_value);
}

uint8_t mixer_get_sidechain(const mixer_state_t* state) {
    if (!state) return 0;
    return state->sidechain_amount;
}

void mixer_toggle_mute(mixer_state_t* state, int drum) {
    if (!state) return;
    
    /* Bounds check */
    if (drum < 0 || drum >= MIXER_DRUM_COUNT) {
        return;
    }
    
    /* Toggle the mute flag */
    state->drum_mute[drum] = !state->drum_mute[drum];
}

uint8_t mixer_get_mute(const mixer_state_t* state, int drum) {
    if (!state) return 0;
    
    /* Bounds check */
    if (drum < 0 || drum >= MIXER_DRUM_COUNT) {
        return 0;
    }
    
    return state->drum_mute[drum];
}

void mixer_set_mute(mixer_state_t* state, int drum, uint8_t mute) {
    if (!state) return;
    
    /* Bounds check */
    if (drum < 0 || drum >= MIXER_DRUM_COUNT) {
        return;
    }
    
    state->drum_mute[drum] = mute ? 1 : 0;
}

uint8_t mixer_get_selected_drum(const mixer_state_t* state) {
    if (!state) return 0;
    return state->selected_drum;
}

void mixer_set_selected_drum(mixer_state_t* state, int drum) {
    if (!state) return;
    
    /* Wrap to valid range */
    drum = drum % MIXER_DRUM_COUNT;
    if (drum < 0) {
        drum += MIXER_DRUM_COUNT;
    }
    
    state->selected_drum = (uint8_t)drum;
}

int32_t mixer_get_tighten_factor(const mixer_state_t* state) {
    if (!state) return MIXER_Q15_ONE;
    
    /* Look up the factor from the table */
    uint8_t idx = state->tighten_amount;
    if (idx > 127) idx = 127;  /* Safety clamp */
    
    return tighten_factor_table[idx];
}

int32_t mixer_get_sidechain_duck(const mixer_state_t* state) {
    if (!state) return MIXER_Q15_ONE;
    
    /* Look up the duck gain from the table */
    uint8_t idx = state->sidechain_amount;
    if (idx > 127) idx = 127;  /* Safety clamp */
    
    return sidechain_duck_table[idx];
}

uint32_t mixer_apply_tighten(const mixer_state_t* state, uint32_t samples) {
    if (!state || samples == 0) return samples;
    
    /* Get the tighten factor (Q15) */
    int32_t factor = mixer_get_tighten_factor(state);
    
    /* Apply factor: samples * factor / 32768
     * Use 64-bit intermediate to avoid overflow, then cast back
     * Note: FM-1 has no 64-bit division, so we use a shift-based approach
     * For simplicity and correctness, we'll use the direct calculation
     * (the compiler will optimize this appropriately) */
    uint64_t result = (uint64_t)samples * (uint64_t)factor;
    uint32_t scaled = (uint32_t)(result >> 15);
    
    /* Ensure minimum of 1 sample */
    return (scaled < 1) ? 1 : scaled;
}

int32_t mixer_apply_sidechain(const mixer_state_t* state, int32_t sample, uint8_t kick_active) {
    if (!state) return sample;
    
    /* Only duck if kick is active and sidechain is enabled */
    if (!kick_active || state->sidechain_amount == 0) {
        return sample;
    }
    
    /* Get the duck gain (Q15) */
    int32_t gain = mixer_get_sidechain_duck(state);
    
    /* Apply gain: sample * gain / 32768
     * Use Q15 multiplication with rounding */
    int64_t product = (int64_t)sample * (int64_t)gain;
    int32_t result = (int32_t)((product + (1 << 14)) >> 15);
    
    return result;
}
