/**
 * BR-DRUM Master Bus Implementation
 * 
 * Stereo output mixing with optional effects and limiting.
 * All processing uses Q15 fixed-point arithmetic.
 */

#include "master_bus.h"
#include <string.h>

// Master volume lookup table (-64 to +63 -> Q15 gain)
// Maps to approximately -60dB to +6dB range
static const int16_t master_volume_gain[128] = {
     100,   110,   121,   133,   146,   160,   176,   193,
    212,   232,   255,   279,   306,   335,   367,   402,
    440,   481,   526,   575,   628,   686,   750,   819,
    896,   979,  1070,  1170,  1279,  1398,  1528,  1670,
   1825,  1995,  2181,  2384,  2606,  2848,  3113,  3403,
   3720,  4068,  4449,  4866,  5323,  5823,  6371,  6971,
   7628,  8347,  9134,  9995, 10937, 11968, 13096, 14331,
  15683, 17164, 18786, 20564, 22513, 24651, 26996, 29567,
  32385, 35474, 38858, 42564, 46620, 51056, 55904, 61201,
  66986, 73301, 80191, 87705, 95894, 104813, 114520, 125077,
 136551, 149011, 162531, 177187, 193061, 210237, 228805, 248857,
 270492, 293812, 318925, 345946, 375000, 406214, 439723, 475667,
 514191, 555447, 600000, 647831, 699121, 754063, 812853, 875695,
 942799, 1014384, 1090677, 1171920, 1258360, 1350256, 1447883, 1551529,
 1661501, 1778120, 1901720, 2032650, 2171270, 2317954, 2473095, 2637101,
 2810396, 2993417, 3186620, 3390472, 3605462, 3832091, 4070879, 4322368,
 4587115, 4865697, 5158710, 5466770, 5790512, 6130592, 6487688, 6862500,
 7255750, 7668180, 8100557, 8553674, 9028350, 9525430, 10045790, 10590335,
 11159997, 11755740, 12378553, 13029460, 13709513, 14419790, 15161400, 15935478,
 16743190, 17585730, 18464320, 19380210, 20334680, 21329040, 22364630, 23442820,
 24565010, 25732640, 26947180, 28210150, 29523130, 30887750, 32305680, 33778630,
 35308370, 36896720, 38545560, 40256830, 42032540, 43874750, 45785580, 47767210
};

int br_drum_master_bus_init(
    br_drum_master_bus_t* bus,
    int16_t* reverb_buf,
    uint32_t reverb_buf_size,
    int16_t* delay_buf,
    uint32_t delay_buf_size,
    uint32_t sample_rate
) {
    if (!bus || !reverb_buf || !delay_buf || reverb_buf_size == 0 || 
        delay_buf_size == 0 || sample_rate == 0) {
        return -1;
    }
    
    // Initialize mixer
    br_drum_mixer_init(&bus->mixer);
    
    // Store buffer references
    bus->reverb_buffer = reverb_buf;
    bus->reverb_buffer_size = reverb_buf_size;
    bus->delay_buffer = delay_buf;
    bus->delay_buffer_size = delay_buf_size;
    bus->sample_rate = sample_rate;
    
    // Initialize effects
    if (br_drum_reverb_init(&bus->reverb, reverb_buf, sample_rate) != 0) {
        return -1;
    }
    
    if (br_drum_delay_init(&bus->delay, delay_buf, delay_buf_size, sample_rate) != 0) {
        return -1;
    }
    
    br_drum_compressor_init(&bus->compressor, sample_rate);
    
    // Default: limiter enabled
    bus->limiter_enabled = 1;
    
    // Initialize effects to bypass by default
    br_drum_reverb_set_bypass(&bus->reverb, 1);
    br_drum_delay_set_bypass(&bus->delay, 1);
    br_drum_compressor_set_bypass(&bus->compressor, 0);  // Compressor on by default
    
    return 0;
}

void br_drum_master_bus_process_sample(
    br_drum_master_bus_t* bus,
    int piece,
    int16_t input_left,
    int16_t input_right,
    int16_t* output_left,
    int16_t* output_right
) {
    if (!bus || !output_left || !output_right) {
        if (output_left) *output_left = 0;
        if (output_right) *output_right = 0;
        return;
    }
    
    // Process through mixer (volume, pan, mute/solo)
    int16_t mixed_left, mixed_right;
    int16_t reverb_send, delay_send;
    
    br_drum_mixer_process_sample(
        &bus->mixer,
        piece,
        input_left,
        input_right,
        &mixed_left,
        &mixed_right,
        &reverb_send,
        &delay_send
    );
    
    // Apply effects sends (simplified: just add to output)
    // In a full implementation, these would go to separate effect buses
    if (!bus->reverb.bypass && reverb_send != 0) {
        int16_t reverb_out = br_drum_reverb_process(&bus->reverb, reverb_send);
        mixed_left = (mixed_left + reverb_out) >> 1;  // Simple mix to avoid clipping
        mixed_right = (mixed_right + reverb_out) >> 1;
    }
    
    if (!bus->delay.bypass && delay_send != 0) {
        int16_t delay_out = br_drum_delay_process(&bus->delay, delay_send);
        mixed_left = (mixed_left + delay_out) >> 1;
        mixed_right = (mixed_right + delay_out) >> 1;
    }
    
    // Apply master volume and pan
    int master_vol_index = bus->mixer.master_volume + 64;  // Convert -64..+63 to 0..127
    if (master_vol_index < 0) master_vol_index = 0;
    if (master_vol_index > 127) master_vol_index = 127;
    
    int32_t master_gain = master_volume_gain[master_vol_index];
    
    // Apply master gain (Q15 multiply)
    int32_t left_out = ((int32_t)mixed_left * master_gain) >> 15;
    int32_t right_out = ((int32_t)mixed_right * master_gain) >> 15;
    
    // Apply master pan if not center
    if (bus->mixer.master_pan != 0) {
        int pan_index = bus->mixer.master_pan + 64;
        if (pan_index < 0) pan_index = 0;
        if (pan_index > 127) pan_index = 127;
        
        // Simple pan: just attenuate one side
        // (Full constant-power panning would be more complex)
        if (bus->mixer.master_pan < 0) {
            // Pan left: attenuate right
            right_out = (right_out * (127 + bus->mixer.master_pan)) >> 7;
        } else {
            // Pan right: attenuate left
            left_out = (left_out * (127 - bus->mixer.master_pan)) >> 7;
        }
    }
    
    // Apply limiter/compressor if enabled
    if (bus->limiter_enabled) {
        left_out = br_drum_compressor_process(&bus->compressor, (int16_t)left_out);
        right_out = br_drum_compressor_process(&bus->compressor, (int16_t)right_out);
    }
    
    // Final clamp to Q15 range
    if (left_out > 32767) left_out = 32767;
    if (left_out < -32768) left_out = -32768;
    if (right_out > 32767) right_out = 32767;
    if (right_out < -32768) right_out = -32768;
    
    *output_left = (int16_t)left_out;
    *output_right = (int16_t)right_out;
}

void br_drum_master_bus_set_volume(br_drum_master_bus_t* bus, int8_t volume) {
    if (!bus) return;
    br_drum_mixer_set_master_volume(&bus->mixer, volume);
}

int8_t br_drum_master_bus_get_volume(const br_drum_master_bus_t* bus) {
    if (!bus) return 0;
    return br_drum_mixer_get_master_volume(&bus->mixer);
}

void br_drum_master_bus_set_pan(br_drum_master_bus_t* bus, int8_t pan) {
    if (!bus) return;
    br_drum_mixer_set_master_pan(&bus->mixer, pan);
}

int8_t br_drum_master_bus_get_pan(const br_drum_master_bus_t* bus) {
    if (!bus) return 0;
    return br_drum_mixer_get_master_pan(&bus->mixer);
}

void br_drum_master_bus_set_limiter(br_drum_master_bus_t* bus, uint8_t enabled) {
    if (!bus) return;
    bus->limiter_enabled = enabled ? 1 : 0;
}

uint8_t br_drum_master_bus_get_limiter(const br_drum_master_bus_t* bus) {
    if (!bus) return 0;
    return bus->limiter_enabled;
}

void br_drum_master_bus_set_reverb_enabled(br_drum_master_bus_t* bus, uint8_t enabled) {
    if (!bus) return;
    br_drum_reverb_set_bypass(&bus->reverb, !enabled);
}

void br_drum_master_bus_set_delay_enabled(br_drum_master_bus_t* bus, uint8_t enabled) {
    if (!bus) return;
    br_drum_delay_set_bypass(&bus->delay, !enabled);
}