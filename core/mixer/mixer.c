/**
 * BR-DRUM Mixer Implementation
 * 
 * Fixed-point Q15 arithmetic throughout.
 */

#include "mixer.h"
#include <string.h>

// Volume lookup table (0-127 -> Q15 gain)
static const int16_t volume_gain[128] = {
     0,   258,   516,   774,  1032,  1290,  1548,  1806,
  2064,  2322,  2580,  2838,  3096,  3354,  3612,  3870,
  4128,  4386,  4644,  4902,  5160,  5418,  5676,  5934,
  6192,  6450,  6708,  6966,  7224,  7482,  7740,  7998,
  8256,  8514,  8772,  9030,  9288,  9546,  9804, 10062,
 10320, 10578, 10836, 11094, 11352, 11610, 11868, 12126,
 12384, 12642, 12900, 13158, 13416, 13674, 13932, 14190,
 14448, 14706, 14964, 15222, 15480, 15738, 15996, 16254,
 16513, 16771, 17029, 17287, 17545, 17803, 18061, 18319,
 18577, 18835, 19093, 19351, 19609, 19867, 20125, 20383,
 20641, 20899, 21157, 21415, 21673, 21931, 22189, 22447,
 22705, 22963, 23221, 23479, 23737, 23995, 24253, 24511,
 24769, 25027, 25285, 25543, 25801, 26059, 26317, 26575,
 26833, 27091, 27349, 27607, 27865, 28123, 28381, 28639,
 28897, 29155, 29413, 29671, 29929, 30187, 30445, 30703,
 30961, 31219, 31477, 31735, 31993, 32251, 32509, 32767
};

// Pan lookup tables (constant power panning)
static const int16_t pan_gain_l[128] = {
 32767, 32764, 32757, 32744, 32727, 32705, 32678, 32646,
 32609, 32567, 32520, 32468, 32412, 32350, 32284, 32213,
 32137, 32056, 31970, 31880, 31785, 31684, 31580, 31470,
 31356, 31236, 31113, 30984, 30851, 30713, 30571, 30424,
 30272, 30116, 29955, 29790, 29621, 29446, 29268, 29085,
 28897, 28706, 28510, 28309, 28105, 27896, 27683, 27466,
 27244, 27019, 26789, 26556, 26318, 26077, 25831, 25582,
 25329, 25072, 24811, 24546, 24278, 24006, 23731, 23452,
 23169, 22883, 22594, 22301, 22004, 21705, 21402, 21096,
 20787, 20474, 20159, 19840, 19519, 19194, 18867, 18537,
 18204, 17868, 17530, 17189, 16845, 16499, 16150, 15799,
 15446, 15090, 14732, 14372, 14009, 13645, 13278, 12909,
 12539, 12166, 11792, 11416, 11038, 10659, 10278,  9895,
  9511,  9126,  8739,  8351,  7961,  7571,  7179,  6786,
  6392,  5997,  5601,  5205,  4807,  4409,  4011,  3611,
  3211,  2811,  2410,  2009,  1607,  1206,   804,   402
};

static const int16_t pan_gain_r[128] = {
     0,   402,   804,  1206,  1607,  2009,  2410,  2811,
  3211,  3611,  4011,  4409,  4807,  5205,  5601,  5997,
  6392,  6786,  7179,  7571,  7961,  8351,  8739,  9126,
  9511,  9895, 10278, 10659, 11038, 11416, 11792, 12166,
 12539, 12909, 13278, 13645, 14009, 14372, 14732, 15090,
 15446, 15799, 16150, 16499, 16845, 17189, 17530, 17868,
 18204, 18537, 18867, 19194, 19519, 19840, 20159, 20474,
 20787, 21096, 21402, 21705, 22004, 22301, 22594, 22883,
 23169, 23452, 23731, 24006, 24278, 24546, 24811, 25072,
 25329, 25582, 25831, 26077, 26318, 26556, 26789, 27019,
 27244, 27466, 27683, 27896, 28105, 28309, 28510, 28706,
 28897, 29085, 29268, 29446, 29621, 29790, 29955, 30116,
 30272, 30424, 30571, 30713, 30851, 30984, 31113, 31236,
 31356, 31470, 31580, 31684, 31785, 31880, 31970, 32056,
 32137, 32213, 32284, 32350, 32412, 32468, 32520, 32567,
 32609, 32646, 32678, 32705, 32727, 32744, 32757, 32764
};

void br_drum_mixer_init(br_drum_mixer_t* mixer) {
    if (!mixer) return;
    
    // Zero all piece settings
    memset(mixer->pieces, 0, sizeof(mixer->pieces));
    
    // Set default values for each piece
    for (int i = 0; i < BR_DRUM_MAX_PIECES; i++) {
        mixer->pieces[i].volume = 100;      // Default volume
        mixer->pieces[i].pan = 0;           // Center
        mixer->pieces[i].reverb_send = 0;   // No reverb by default
        mixer->pieces[i].delay_send = 0;    // No delay by default
        mixer->pieces[i].mute = 0;          // Not muted
        mixer->pieces[i].solo = 0;          // Not soloed
    }
    
    // Default master settings
    mixer->master_volume = 100;
    mixer->master_pan = 0;
    mixer->solo_active = 0;
}

void br_drum_mixer_set_volume(br_drum_mixer_t* mixer, int piece, uint8_t volume) {
    if (!mixer || piece < 0 || piece >= BR_DRUM_MAX_PIECES) return;
    mixer->pieces[piece].volume = (volume > BR_DRUM_VOLUME_MAX) ? 
        BR_DRUM_VOLUME_MAX : volume;
}

uint8_t br_drum_mixer_get_volume(const br_drum_mixer_t* mixer, int piece) {
    if (!mixer || piece < 0 || piece >= BR_DRUM_MAX_PIECES) return 0;
    return mixer->pieces[piece].volume;
}

void br_drum_mixer_set_pan(br_drum_mixer_t* mixer, int piece, int8_t pan) {
    if (!mixer || piece < 0 || piece >= BR_DRUM_MAX_PIECES) return;
    // Clamp to valid range
    if (pan < BR_DRUM_PAN_LEFT) pan = BR_DRUM_PAN_LEFT;
    if (pan > BR_DRUM_PAN_RIGHT) pan = BR_DRUM_PAN_RIGHT;
    mixer->pieces[piece].pan = pan;
}

int8_t br_drum_mixer_get_pan(const br_drum_mixer_t* mixer, int piece) {
    if (!mixer || piece < 0 || piece >= BR_DRUM_MAX_PIECES) return 0;
    return mixer->pieces[piece].pan;
}

void br_drum_mixer_set_reverb_send(br_drum_mixer_t* mixer, int piece, uint8_t send) {
    if (!mixer || piece < 0 || piece >= BR_DRUM_MAX_PIECES) return;
    mixer->pieces[piece].reverb_send = (send > 127) ? 127 : send;
}

uint8_t br_drum_mixer_get_reverb_send(const br_drum_mixer_t* mixer, int piece) {
    if (!mixer || piece < 0 || piece >= BR_DRUM_MAX_PIECES) return 0;
    return mixer->pieces[piece].reverb_send;
}

void br_drum_mixer_set_delay_send(br_drum_mixer_t* mixer, int piece, uint8_t send) {
    if (!mixer || piece < 0 || piece >= BR_DRUM_MAX_PIECES) return;
    mixer->pieces[piece].delay_send = (send > 127) ? 127 : send;
}

uint8_t br_drum_mixer_get_delay_send(const br_drum_mixer_t* mixer, int piece) {
    if (!mixer || piece < 0 || piece >= BR_DRUM_MAX_PIECES) return 0;
    return mixer->pieces[piece].delay_send;
}

void br_drum_mixer_set_mute(br_drum_mixer_t* mixer, int piece, uint8_t mute) {
    if (!mixer || piece < 0 || piece >= BR_DRUM_MAX_PIECES) return;
    mixer->pieces[piece].mute = mute ? 1 : 0;
}

uint8_t br_drum_mixer_get_mute(const br_drum_mixer_t* mixer, int piece) {
    if (!mixer || piece < 0 || piece >= BR_DRUM_MAX_PIECES) return 0;
    return mixer->pieces[piece].mute;
}

void br_drum_mixer_set_solo(br_drum_mixer_t* mixer, int piece, uint8_t solo) {
    if (!mixer || piece < 0 || piece >= BR_DRUM_MAX_PIECES) return;
    mixer->pieces[piece].solo = solo ? 1 : 0;
    
    // Update solo_active flag
    mixer->solo_active = 0;
    for (int i = 0; i < BR_DRUM_MAX_PIECES; i++) {
        if (mixer->pieces[i].solo) {
            mixer->solo_active = 1;
            break;
        }
    }
}

uint8_t br_drum_mixer_get_solo(const br_drum_mixer_t* mixer, int piece) {
    if (!mixer || piece < 0 || piece >= BR_DRUM_MAX_PIECES) return 0;
    return mixer->pieces[piece].solo;
}

void br_drum_mixer_set_master_volume(br_drum_mixer_t* mixer, int8_t volume) {
    if (!mixer) return;
    // Clamp to valid range
    if (volume < -64) volume = -64;
    if (volume > 63) volume = 63;
    mixer->master_volume = volume;
}

int8_t br_drum_mixer_get_master_volume(const br_drum_mixer_t* mixer) {
    if (!mixer) return 0;
    return mixer->master_volume;
}

void br_drum_mixer_set_master_pan(br_drum_mixer_t* mixer, int8_t pan) {
    if (!mixer) return;
    // Clamp to valid range
    if (pan < BR_DRUM_PAN_LEFT) pan = BR_DRUM_PAN_LEFT;
    if (pan > BR_DRUM_PAN_RIGHT) pan = BR_DRUM_PAN_RIGHT;
    mixer->master_pan = pan;
}

int8_t br_drum_mixer_get_master_pan(const br_drum_mixer_t* mixer) {
    if (!mixer) return 0;
    return mixer->master_pan;
}

void br_drum_mixer_process_sample(
    const br_drum_mixer_t* mixer,
    int piece,
    int16_t input_left,
    int16_t input_right,
    int16_t* output_left,
    int16_t* output_right,
    int16_t* reverb_send,
    int16_t* delay_send
) {
    if (!mixer || piece < 0 || piece >= BR_DRUM_MAX_PIECES || 
        !output_left || !output_right) {
        if (output_left) *output_left = 0;
        if (output_right) *output_right = 0;
        if (reverb_send) *reverb_send = 0;
        if (delay_send) *delay_send = 0;
        return;
    }
    
    const br_drum_piece_mixer_t* p = &mixer->pieces[piece];
    
    // Check mute/solo logic
    // If any piece is soloed, only play soloed pieces
    // If this piece is muted, don't play it
    int should_play = 1;
    
    if (p->mute) {
        should_play = 0;
    } else if (mixer->solo_active) {
        // Any solo active? Only play soloed pieces
        if (!p->solo) {
            should_play = 0;
        }
    }
    
    if (!should_play) {
        *output_left = 0;
        *output_right = 0;
        if (reverb_send) *reverb_send = 0;
        if (delay_send) *delay_send = 0;
        return;
    }
    
    // Apply volume (Q15 multiply)
    int32_t vol_gain = volume_gain[p->volume];
    int32_t left_sample = ((int32_t)input_left * vol_gain) >> 15;
    int32_t right_sample = ((int32_t)input_right * vol_gain) >> 15;
    
    // Apply pan (constant power panning)
    // Pan range: -64 to +63, map to table index 0-127
    // At center (pan=0), index=64, both gains should be ~0.707 (constant power)
    int pan_index = p->pan + 64;
    if (pan_index < 0) pan_index = 0;
    if (pan_index > 127) pan_index = 127;
    
    int32_t pan_l = pan_gain_l[pan_index];
    int32_t pan_r = pan_gain_r[pan_index];
    
    // For constant power panning at center, we want gain ~0.707 on each side
    // But our tables give full gain at extremes and ~0.707 at center
    // So we need to NOT apply pan when it's center, or adjust the tables
    // Simple approach: only apply pan if not center
    if (p->pan != 0) {
        left_sample = (left_sample * pan_l) >> 15;
        right_sample = (right_sample * pan_r) >> 15;
    }
    
    // Clamp to Q15 range
    if (left_sample > 32767) left_sample = 32767;
    if (left_sample < -32768) left_sample = -32768;
    if (right_sample > 32767) right_sample = 32767;
    if (right_sample < -32768) right_sample = -32768;
    
    *output_left = (int16_t)left_sample;
    *output_right = (int16_t)right_sample;
    
    // Calculate send levels (Q15)
    if (reverb_send) {
        int32_t reverb_gain = volume_gain[p->reverb_send];
        *reverb_send = (int16_t)(((int32_t)input_left * reverb_gain) >> 15);
    }
    
    if (delay_send) {
        int32_t delay_gain = volume_gain[p->delay_send];
        *delay_send = (int16_t)(((int32_t)input_left * delay_gain) >> 15);
    }
}

uint8_t br_drum_mixer_is_solo_active(const br_drum_mixer_t* mixer) {
    if (!mixer) return 0;
    return mixer->solo_active;
}