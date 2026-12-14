/**
 * BR-DRUM Row Sequencer Implementation
 * 
 * Multi-mode row sequencer where each drum row can be set to:
 * - RANDOM: stochastic triggering with configurable probability
 * - EUCLIDEAN: Euclidean rhythm generation (Bjorklund algorithm)
 * - GRIDS: XY map interpolation from Grids pattern generator
 * - MIDI: external MIDI input passthrough
 */

#include "row_sequencer.h"

/* Map every drum row to one of the three Grids pattern parts. */
static const uint8_t grids_row_part[10] = {
    GRIDS_PART_BD, GRIDS_PART_SD, GRIDS_PART_HH, GRIDS_PART_HH,
    GRIDS_PART_SD, GRIDS_PART_BD, GRIDS_PART_BD, GRIDS_PART_BD,
    GRIDS_PART_SD, GRIDS_PART_SD
};

/* Simple LFSR for deterministic randomness */
static uint32_t row_seq_prng_next(uint32_t* state)
{
    /* 16-bit LFSR with taps at 16, 14, 13, 11 */
    uint32_t bit = ((*state >> 0) ^ (*state >> 2) ^ (*state >> 3) ^ (*state >> 5)) & 1u;
    *state = (*state >> 1) | (bit << 15);
    return *state;
}

static void row_seq_bjorklund_build(int level,
                                    const uint8_t* counts,
                                    const uint8_t* remainders,
                                    uint8_t* pattern,
                                    uint8_t* index)
{
    uint8_t count;

    if (level == -1) {
        pattern[(*index)++] = 0;
    } else if (level == -2) {
        pattern[(*index)++] = 1;
    } else {
        for (count = 0; count < counts[level]; count++) {
            row_seq_bjorklund_build(level - 1, counts, remainders, pattern, index);
        }
        if (remainders[level] != 0) {
            row_seq_bjorklund_build(level - 2, counts, remainders, pattern, index);
        }
    }
}

void row_seq_init(row_sequencer_t* seq, grids_pattern_generator_t* grids)
{
    uint8_t i;
    uint32_t b;
    
    /* Clear state manually (no string.h in embedded); 32-bit index: the struct is bigger than 255 bytes */
    for (b = 0; b < sizeof(row_sequencer_t); b++) {
        ((uint8_t*)seq)[b] = 0;
    }
    
    seq->grids = grids;
    seq->bpm = 120;
    seq->current_step = 0;
    seq->step_counter = 0;
    seq->samples_per_step = (44100 * 60) / (seq->bpm * 4);  /* Sixteenth notes */
    
    /* Initialize each row to GRIDS mode by default */
    for (i = 0; i < 10; i++) {
        seq->rows[i].mode = ROW_MODE_GRIDS;
        seq->rows[i].enabled = 1;
        seq->rows[i].triggered = 0;
        seq->rows[i].accent = 0;
        
        /* Default random config */
        seq->rows[i].random.probability = 64;  /* 50% */
        seq->rows[i].random.prng_state = 0xACE1u + i;  /* Different seed per row */
        
        /* Default Euclidean config */
        seq->rows[i].euclidean.pulses = 4;
        seq->rows[i].euclidean.rotation = 0;
        seq->rows[i].euclidean.step = 0;
        
        /* Default Turing config */
        seq->rows[i].turing.seed_length = 8;
        seq->rows[i].turing.seed = 0xACE1u + i;
        seq->rows[i].turing.mutation_rate = 32;  /* ~25% mutation */
    }
    
    /* Generate initial Euclidean patterns */
    for (i = 0; i < 10; i++) {
        row_seq_generate_euclidean(&seq->rows[i].euclidean);
    }
    
    /* Generate initial Turing patterns */
    for (i = 0; i < 10; i++) {
        row_seq_generate_turing(&seq->rows[i].turing);
    }
}

void row_seq_set_mode(row_sequencer_t* seq, uint8_t row, row_mode_t mode)
{
    if (row < 10 && mode < ROW_MODE_COUNT) {
        seq->rows[row].mode = mode;
    }
}

row_mode_t row_seq_get_mode(const row_sequencer_t* seq, uint8_t row)
{
    return (row < 10) ? seq->rows[row].mode : ROW_MODE_GRIDS;
}

void row_seq_set_enabled(row_sequencer_t* seq, uint8_t row, uint8_t enabled)
{
    if (row < 10) {
        seq->rows[row].enabled = enabled;
    }
}

void row_seq_set_euclidean(row_sequencer_t* seq, uint8_t row, uint8_t pulses)
{
    if (row < 10 && pulses > 0 && pulses <= ROW_SEQ_MAX_STEPS) {
        seq->rows[row].euclidean.pulses = pulses;
        row_seq_generate_euclidean(&seq->rows[row].euclidean);
    }
}

void row_seq_set_euclidean_rotation(row_sequencer_t* seq, uint8_t row, uint8_t rotation)
{
    if (row < 10) {
        seq->rows[row].euclidean.rotation = rotation % ROW_SEQ_MAX_STEPS;
        row_seq_generate_euclidean(&seq->rows[row].euclidean);
    }
}

void row_seq_set_random_prob(row_sequencer_t* seq, uint8_t row, uint8_t probability)
{
    if (row < 10) {
        seq->rows[row].random.probability = probability;
    }
}

void row_seq_set_turing(row_sequencer_t* seq, uint8_t row, uint8_t seed_length, uint8_t mutation_rate)
{
    if (row < 10 && seed_length >= 4 && seed_length <= 16) {
        seq->rows[row].turing.seed_length = seed_length;
        seq->rows[row].turing.mutation_rate = mutation_rate;
        row_seq_generate_turing(&seq->rows[row].turing);
    }
}

void row_seq_set_bpm(row_sequencer_t* seq, int bpm)
{
    if (bpm >= 40 && bpm <= 300) {
        seq->bpm = bpm;
        seq->samples_per_step = (44100 * 60) / (bpm * 4);
    }
}

void row_seq_midi_trigger(row_sequencer_t* seq, uint8_t row)
{
    if (row < 10) {
        seq->midi_trigger[row] = 1;
    }
}

void row_seq_generate_euclidean(euclidean_config_t* config)
{
    uint8_t counts[ROW_SEQ_MAX_STEPS];
    uint8_t remainders[ROW_SEQ_MAX_STEPS];
    uint8_t canonical[ROW_SEQ_MAX_STEPS];
    uint8_t pulses = config->pulses;
    uint8_t steps = ROW_SEQ_MAX_STEPS;
    uint8_t level = 0;
    uint8_t divisor;
    uint8_t index = 0;
    uint8_t i;

    if (pulses == 0 || pulses > steps) {
        for (i = 0; i < steps; i++) {
            config->pattern[i] = 0;
        }
        return;
    }

    if (pulses == steps) {
        for (i = 0; i < steps; i++) {
            config->pattern[i] = 1;
        }
        return;
    }

    divisor = steps - pulses;
    remainders[0] = pulses;
    while (remainders[level] > 1) {
        counts[level] = divisor / remainders[level];
        remainders[level + 1] = divisor % remainders[level];
        divisor = remainders[level];
        level++;
    }
    counts[level] = divisor;

    row_seq_bjorklund_build((int)level, counts, remainders, canonical, &index);

    for (i = 0; i < steps; i++) {
        config->pattern[(i + config->rotation) % steps] = canonical[i];
    }
}

void row_seq_generate_turing(turing_config_t* config)
{
    /* Turing machine: generate pattern from seed, then evolve it */
    uint8_t i;
    uint32_t seed = config->seed;
    uint8_t seed_length = config->seed_length;
    
    /* Generate initial pattern from seed bits */
    for (i = 0; i < ROW_SEQ_MAX_STEPS; i++) {
        /* Use seed bit at position (i % seed_length) */
        uint8_t bit = (seed >> (i % seed_length)) & 1;
        config->pattern[i] = bit ? 1 : 0;
    }
    
    /* Evolve the pattern a few times to create more complex rhythms */
    for (uint8_t gen = 0; gen < 3; gen++) {
    uint8_t new_pattern[ROW_SEQ_MAX_STEPS];
        
    for (i = 0; i < ROW_SEQ_MAX_STEPS; i++) {
        /* Simple cellular automaton rule: count neighbors */
        uint8_t left = config->pattern[(i - 1 + ROW_SEQ_MAX_STEPS) % ROW_SEQ_MAX_STEPS];
        uint8_t center = config->pattern[i];
        uint8_t right = config->pattern[(i + 1) % ROW_SEQ_MAX_STEPS];
        uint8_t sum = left + center + right;
            
        /* Rule: if sum is 1 or 2, keep; if 0 or 3, flip with mutation probability */
        if (sum == 1 || sum == 2) {
            new_pattern[i] = center;
        } else {
            uint32_t rand_val = row_seq_prng_next(&seed) & 0x7F;
            new_pattern[i] = (rand_val < config->mutation_rate) ? (1 - center) : center;
        }
    }
        
    /* Copy back manually (no memcpy in embedded) */
    for (i = 0; i < ROW_SEQ_MAX_STEPS; i++) {
        config->pattern[i] = new_pattern[i];
    }
    }
    }

void row_seq_tick(row_sequencer_t* seq, uint32_t num_samples)
{
    uint8_t i;
    
    /* Advance step counter */
    seq->step_counter += num_samples;
    
    /* Only evaluate rows when step actually advances (Issue #123) */
    int step_advanced = 0;
    if (seq->step_counter >= seq->samples_per_step) {
        seq->step_counter -= seq->samples_per_step;
        seq->current_step = (seq->current_step + 1) % ROW_SEQ_MAX_STEPS;
        step_advanced = 1;
        
        /* Update Grids if needed */
        if (seq->grids) {
            grids_tick(seq->grids);
        }
    }
    
    /* If step didn't advance, clear triggers and return */
    if (!step_advanced) {
        for (i = 0; i < 10; i++) {
            seq->rows[i].triggered = 0;
            seq->rows[i].accent = 0;
        }
        return;
    }
    
    /* Evaluate each row based on its mode (only on step transitions) */
    for (i = 0; i < 10; i++) {
        row_state_t* row = &seq->rows[i];
        
        row->triggered = 0;
        row->accent = 0;
        
        if (!row->enabled) {
            continue;
        }
        
        switch (row->mode) {
        case ROW_MODE_RANDOM:
            /* Random triggering based on probability */
            {
                uint32_t rand_val = row_seq_prng_next(&row->random.prng_state) & 0x7F;
                if (rand_val < row->random.probability) {
                    row->triggered = 1;
                    /* Accents on high random values */
                    if (rand_val > 100) {
                        row->accent = 1;
                    }
                }
            }
            break;
            
        case ROW_MODE_EUCLIDEAN:
            /* Euclidean rhythm */
            if (row->euclidean.pattern[seq->current_step]) {
                row->triggered = 1;
                /* Accents on first pulse of each cycle */
                if (seq->current_step == 0) {
                    row->accent = 1;
                }
            }
            break;
            
        case ROW_MODE_GRIDS:
            /* Grids XY map interpolation */
            if (seq->grids) {
                uint8_t triggers = grids_get_triggers(seq->grids);
                uint8_t accents = grids_get_accents(seq->grids);
                
                /* All rows can use Grids; related drum voices share a part. */
                uint8_t part = grids_row_part[i];
                if (triggers & (1u << part)) {
                    row->triggered = 1;
                }
                if (accents & (1u << part)) {
                    row->accent = 1;
                }
            }
            break;
            
        case ROW_MODE_MIDI:
            /* MIDI input passthrough */
            if (seq->midi_trigger[i]) {
                row->triggered = 1;
                seq->midi_trigger[i] = 0;  /* Clear after one step */
            }
            break;
            
        case ROW_MODE_TURING:
            /* Turing machine pattern */
            if (row->turing.pattern[seq->current_step]) {
                row->triggered = 1;
                /* Accents on every 4th step */
                if (seq->current_step % 4 == 0) {
                    row->accent = 1;
                }
            }
            break;

        case ROW_MODE_COUNT:
            break;
        }
    }
}

uint8_t row_seq_get_trigger(const row_sequencer_t* seq, uint8_t row)
{
    return (row < 10) ? seq->rows[row].triggered : 0;
}

uint8_t row_seq_get_accent(const row_sequencer_t* seq, uint8_t row)
{
    return (row < 10) ? seq->rows[row].accent : 0;
}

uint8_t row_seq_get_step(const row_sequencer_t* seq)
{
    return seq->current_step;
}