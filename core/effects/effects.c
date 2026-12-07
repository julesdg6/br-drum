/**
 * BR-DRUM Effects Implementation
 * 
 * All effects use Q15 fixed-point arithmetic.
 * No dynamic allocation in audio path.
 */

#include "effects.h"
#include <string.h>

// ============================================================================
// REVERB (Schroeder: 4 combs + 2 allpass)
// ============================================================================

// Comb filter delays for reverb (prime numbers to avoid resonances)
// At 44.1kHz these give reasonable decay times
static const uint32_t comb_delays[BR_DRUM_REVERB_COMB_FILTERS] = {
    1557, 1617, 1491, 1422  // Samples at 44.1kHz
};

// Allpass filter delays for reverb
static const uint32_t allpass_delays[BR_DRUM_REVERB_ALLPASS_FILTERS] = {
    225, 556  // Samples at 44.1kHz
};

int br_drum_reverb_init(br_drum_reverb_t* reverb, int16_t* buffer_pool, uint32_t sample_rate) {
    if (!reverb || !buffer_pool) return -1;
    (void)sample_rate;  // Used for documentation; delays are precomputed
    
    // Initialize comb filters
    // Each comb filter has its own delay line of comb_delays[i] samples
    int16_t* buf_ptr = buffer_pool;
    for (int i = 0; i < BR_DRUM_REVERB_COMB_FILTERS; i++) {
        reverb->combs[i].buffer = buf_ptr;
        reverb->combs[i].buffer_size = comb_delays[i];
        reverb->combs[i].write_pos = 0;
        reverb->combs[i].feedback = 27000;  // Q15 feedback ~0.82
        memset(buf_ptr, 0, comb_delays[i] * sizeof(int16_t));
        buf_ptr += comb_delays[i];
    }
    
    // Initialize allpass filters
    for (int i = 0; i < BR_DRUM_REVERB_ALLPASS_FILTERS; i++) {
        reverb->allpasses[i].buffer = buf_ptr;
        reverb->allpasses[i].buffer_size = allpass_delays[i];
        reverb->allpasses[i].write_pos = 0;
        reverb->allpasses[i].feedback = 16384;  // Q15 feedback ~0.5
        memset(buf_ptr, 0, allpass_delays[i] * sizeof(int16_t));
        buf_ptr += allpass_delays[i];
    }
    
    reverb->input_gain = 20000;   // Q15 input gain ~0.61
    reverb->output_gain = 25000;  // Q15 output gain ~0.76
    reverb->bypass = 0;
    
    return 0;
}

int16_t br_drum_reverb_process(br_drum_reverb_t* reverb, int16_t input) {
    if (!reverb) return 0;
    
    // Bypass check
    if (reverb->bypass) {
        return input;
    }
    
    // Apply input gain
    int32_t in = ((int32_t)input * reverb->input_gain) >> 15;
    
    // Parallel comb filters
    // Each comb filter: output[n] = input[n] + feedback * output[n - delay]
    // We implement this by reading the sample that was written `delay` samples ago
    int32_t comb_sum = 0;
    for (int i = 0; i < BR_DRUM_REVERB_COMB_FILTERS; i++) {
        br_drum_comb_filter_t* comb = &reverb->combs[i];
        
        // Read position: the sample written `buffer_size` samples ago
        // Since write_pos points to where we'll write NEXT,
        // the oldest sample is at write_pos (it will be overwritten)
        int32_t delayed = comb->buffer[comb->write_pos];
        
        // Write new sample: input + feedback * delayed (recirculation)
        int32_t feedback_sample = ((delayed * comb->feedback) >> 15);
        int32_t new_sample = in + feedback_sample;
        
        // Clamp to prevent overflow
        if (new_sample > 32767) new_sample = 32767;
        if (new_sample < -32768) new_sample = -32768;
        
        comb->buffer[comb->write_pos] = (int16_t)new_sample;
        
        // Advance write position (circular buffer)
        comb->write_pos++;
        if (comb->write_pos >= comb->buffer_size) {
            comb->write_pos = 0;
        }
        
        // Sum the delayed outputs
        comb_sum += delayed;
    }
    
    // Average comb outputs
    int32_t reverb_signal = comb_sum >> 2;  // Divide by 4
    
    // Series allpass filters (for diffusion)
    for (int i = 0; i < BR_DRUM_REVERB_ALLPASS_FILTERS; i++) {
        br_drum_allpass_filter_t* ap = &reverb->allpasses[i];
        
        // Read from delay line
        int32_t delayed = ap->buffer[ap->write_pos];
        
        // Allpass filter: output = -feedback * input + delayed + feedback * delayed
        int32_t feedback_delayed = ((delayed * ap->feedback) >> 15);
        int32_t output = -reverb_signal + delayed + feedback_delayed;
        
        // Write input to delay line
        ap->buffer[ap->write_pos] = (int16_t)reverb_signal;
        
        // Advance write position
        ap->write_pos++;
        if (ap->write_pos >= ap->buffer_size) {
            ap->write_pos = 0;
        }
        
        reverb_signal = output;
    }
    
    // Apply output gain
    int32_t output = (reverb_signal * reverb->output_gain) >> 15;
    
    // Clamp to Q15 range
    if (output > 32767) output = 32767;
    if (output < -32768) output = -32768;
    
    return (int16_t)output;
}

void br_drum_reverb_set_params(br_drum_reverb_t* reverb, uint8_t room_size, 
                                uint8_t damping, uint8_t width) {
    if (!reverb) return;
    
    // Room size affects comb filter feedback (larger = more feedback)
    int32_t base_feedback = 20000 + (room_size * 100);  // Scale 0-127 to reasonable range
    for (int i = 0; i < BR_DRUM_REVERB_COMB_FILTERS; i++) {
        reverb->combs[i].feedback = base_feedback;
    }
    
    // Damping affects allpass feedback (more damping = less feedback)
    int32_t ap_feedback = 20000 - (damping * 50);
    if (ap_feedback < 10000) ap_feedback = 10000;  // Minimum feedback
    for (int i = 0; i < BR_DRUM_REVERB_ALLPASS_FILTERS; i++) {
        reverb->allpasses[i].feedback = ap_feedback;
    }
    
    // Width could control input gain distribution (not implemented in mono)
    (void)width;  // Unused for now
}

void br_drum_reverb_set_bypass(br_drum_reverb_t* reverb, uint8_t bypass) {
    if (!reverb) return;
    reverb->bypass = bypass ? 1 : 0;
}

// ============================================================================
// DELAY (Single tap with feedback and filter)
// ============================================================================

int br_drum_delay_init(br_drum_delay_t* delay, int16_t* buffer, 
                       uint32_t buffer_size, uint32_t sample_rate) {
    if (!delay || !buffer || buffer_size == 0) return -1;
    
    delay->buffer = buffer;
    delay->buffer_size = buffer_size;
    delay->write_pos = 0;
    delay->delay_time = (sample_rate * 250) / 1000;  // Default 250ms
    if (delay->delay_time >= buffer_size) {
        delay->delay_time = buffer_size - 1;
    }
    
    delay->feedback = 25000;      // Q15 feedback ~0.76
    delay->filter_coeff = 10000;  // Q15 filter coefficient ~0.3 (low-pass)
    delay->filter_state = 0;
    delay->dry_wet = 16384;       // Q15 dry/wet mix (50/50)
    delay->bypass = 0;
    
    memset(buffer, 0, buffer_size * sizeof(int16_t));
    
    return 0;
}

int16_t br_drum_delay_process(br_drum_delay_t* delay, int16_t input) {
    if (!delay) return 0;
    
    // Bypass check
    if (delay->bypass) {
        return input;
    }
    
    // Read delayed sample
    // Calculate read position: write_pos - delay_time (with wraparound)
    int32_t read_pos = (int32_t)delay->write_pos - (int32_t)delay->delay_time;
    while (read_pos < 0) {
        read_pos += delay->buffer_size;
    }
    read_pos %= delay->buffer_size;
    
    int32_t delayed = delay->buffer[read_pos];
    
    // Apply low-pass filter to feedback path
    int32_t filtered = ((delayed - delay->filter_state) * delay->filter_coeff) >> 15;
    delay->filter_state += filtered;
    
    // Write new sample (input + filtered feedback)
    int32_t feedback_sample = ((delay->filter_state * delay->feedback) >> 15);
    int32_t new_sample = input + feedback_sample;
    
    // Clamp to prevent overflow
    if (new_sample > 32767) new_sample = 32767;
    if (new_sample < -32768) new_sample = -32768;
    
    delay->buffer[delay->write_pos] = (int16_t)new_sample;
    
    // Advance write position (circular buffer)
    delay->write_pos++;
    if (delay->write_pos >= delay->buffer_size) {
        delay->write_pos = 0;
    }
    
    // Apply dry/wet mix
    int32_t dry = ((int32_t)input * (32768 - delay->dry_wet)) >> 15;
    int32_t wet = ((delayed * delay->dry_wet) >> 15);
    int32_t output = dry + wet;
    
    // Clamp to Q15 range
    if (output > 32767) output = 32767;
    if (output < -32768) output = -32768;
    
    return (int16_t)output;
}

void br_drum_delay_set_time(br_drum_delay_t* delay, uint32_t time_ms) {
    if (!delay) return;
    
    // Convert milliseconds to samples (assuming 44.1kHz)
    uint32_t samples = (time_ms * 44100) / 1000;
    if (samples >= delay->buffer_size) {
        samples = delay->buffer_size - 1;
    }
    delay->delay_time = samples;
}

void br_drum_delay_set_feedback(br_drum_delay_t* delay, uint8_t feedback) {
    if (!delay) return;
    
    // Convert 0-127 to Q15 (0-32768)
    delay->feedback = (feedback * 32768) / 127;
}

void br_drum_delay_set_mix(br_drum_delay_t* delay, uint8_t mix) {
    if (!delay) return;
    
    // Convert 0-127 to Q15 (0-32768)
    delay->dry_wet = (mix * 32768) / 127;
}

void br_drum_delay_set_bypass(br_drum_delay_t* delay, uint8_t bypass) {
    if (!delay) return;
    delay->bypass = bypass ? 1 : 0;
}

// ============================================================================
// COMPRESSOR (Basic threshold/ratio/attack/release)
// ============================================================================

void br_drum_compressor_init(br_drum_compressor_t* comp, uint32_t sample_rate) {
    if (!comp) return;
    
    comp->threshold = -12000;     // Q15 threshold ~-0.37 (-12 dBFS approx)
    comp->ratio = 4 * 4096;       // Q12 ratio 4:1 (4 * 4096 = 16384)
    comp->attack_time = (sample_rate * 10) / 1000;   // 10ms attack
    comp->release_time = (sample_rate * 100) / 1000; // 100ms release
    comp->makeup_gain = 25000;    // Q15 makeup gain ~0.76
    comp->envelope = 0;
    comp->current_gain = 32768;   // Q15 unity gain (no compression)
    comp->bypass = 0;
}

int16_t br_drum_compressor_process(br_drum_compressor_t* comp, int16_t input) {
    if (!comp) return 0;
    
    // Bypass check
    if (comp->bypass) {
        return input;
    }
    
    // Envelope follower (peak detection)
    int32_t input_abs = input < 0 ? -input : input;
    if (input_abs > comp->envelope) {
        // Attack: envelope rises quickly
        int32_t attack_inc = (32768 * 1000) / comp->attack_time;
        comp->envelope += attack_inc;
        if (comp->envelope > input_abs) {
            comp->envelope = input_abs;
        }
    } else {
        // Release: envelope falls slowly
        int32_t release_dec = (32768 * 1000) / comp->release_time;
        comp->envelope -= release_dec;
        if (comp->envelope < input_abs) {
            comp->envelope = input_abs;
        }
    }
    
    // Gain calculation
    int32_t gain = 32768;  // Start with unity gain
    
    // Threshold is stored as negative Q15 (e.g., -12000 for -12dB)
    // Compare absolute envelope to absolute threshold
    int32_t threshold_abs = comp->threshold < 0 ? -comp->threshold : comp->threshold;
    
    if (comp->envelope > threshold_abs) {
        // Above threshold: apply compression
        // Calculate how much over threshold we are
        int32_t over_threshold = comp->envelope - threshold_abs;
        
        // Apply ratio: output = threshold + (input - threshold) / ratio
        // In Q12: ratio is stored as ratio * 4096
        int32_t compressed = over_threshold / (comp->ratio >> 12);
        gain = 32768 - (compressed << 3);  // Reduce gain proportionally
        
        if (gain < 0) gain = 0;  // Minimum gain is silence
    }
    
    // Smooth gain changes to avoid clicks
    comp->current_gain = (comp->current_gain * 3 + gain) >> 2;
    
    // Apply gain and makeup
    int32_t output = ((int32_t)input * comp->current_gain) >> 15;
    output = (output * comp->makeup_gain) >> 15;
    
    // Clamp to Q15 range
    if (output > 32767) output = 32767;
    if (output < -32768) output = -32768;
    
    return (int16_t)output;
}

void br_drum_compressor_set_threshold(br_drum_compressor_t* comp, int8_t threshold) {
    if (!comp) return;
    
    // Convert dBFS to Q15 (approximately)
    // -60 dBFS = very quiet, 0 dBFS = full scale
    // Using a simple linear approximation for now
    comp->threshold = -(threshold * 1000);  // Scale -60 to 0 -> -60000 to 0
}

void br_drum_compressor_set_ratio(br_drum_compressor_t* comp, uint8_t ratio) {
    if (!comp) return;
    
    // Store ratio in Q12 format (ratio * 4096)
    if (ratio < 1) ratio = 1;
    if (ratio > 20) ratio = 20;
    comp->ratio = ratio * 4096;
}

void br_drum_compressor_set_attack(br_drum_compressor_t* comp, uint32_t time_ms) {
    if (!comp) return;
    
    // Convert milliseconds to samples (assuming 44.1kHz)
    comp->attack_time = (time_ms * 44100) / 1000;
    if (comp->attack_time < 1) comp->attack_time = 1;
}

void br_drum_compressor_set_release(br_drum_compressor_t* comp, uint32_t time_ms) {
    if (!comp) return;
    
    // Convert milliseconds to samples (assuming 44.1kHz)
    comp->release_time = (time_ms * 44100) / 1000;
    if (comp->release_time < 1) comp->release_time = 1;
}

void br_drum_compressor_set_bypass(br_drum_compressor_t* comp, uint8_t bypass) {
    if (!comp) return;
    comp->bypass = bypass ? 1 : 0;
}