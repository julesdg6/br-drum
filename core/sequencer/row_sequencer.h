/**
 * BR-DRUM Row Sequencer
 * 
 * Multi-mode row sequencer where each drum row can be set to:
 * - RANDOM: stochastic triggering with configurable probability
 * - EUCLIDEAN: Euclidean rhythm generation (Bjorklund algorithm)
 * - GRIDS: XY map interpolation from Grids pattern generator
 * - MIDI: external MIDI input passthrough
 */

#ifndef BR_DRUM_ROW_SEQ_H
#define BR_DRUM_ROW_SEQ_H

#include <stdint.h>
#include "grids.h"

/* Sequencing modes */
typedef enum {
    ROW_MODE_RANDOM = 0,        /* Random triggering */
    ROW_MODE_EUCLIDEAN,         /* Euclidean rhythm */
    ROW_MODE_GRIDS,             /* Grids XY map */
    ROW_MODE_MIDI,              /* MIDI input */
    ROW_MODE_TURING,            /* Turing machine (evolving random seed) */
    ROW_MODE_COUNT
} row_mode_t;

/* Maximum steps per pattern */
#define ROW_SEQ_MAX_STEPS 32

/* Euclidean rhythm configuration */
typedef struct {
    uint8_t pulses;             /* Number of pulses (0 to steps) */
    uint8_t rotation;           /* Cyclic rotation (0 to steps - 1) */
    uint8_t step;               /* Current step counter */
    uint8_t pattern[ROW_SEQ_MAX_STEPS];  /* Generated Euclidean pattern */
} euclidean_config_t;

/* Random sequencing configuration */
typedef struct {
    uint8_t probability;        /* Trigger probability (0-127) */
    uint32_t prng_state;        /* PRNG state */
} random_config_t;

/* Grids mode configuration (Issue #189) */
typedef struct {
    uint8_t sensitivity;        /* Per-row sensitivity/velocity scaling (0-127) */
} grids_config_t;

/* Turing machine configuration */
typedef struct {
    uint8_t pattern[ROW_SEQ_MAX_STEPS];  /* Current Turing pattern */
    uint8_t seed_length;        /* Length of the seed (4-16 bits) */
    uint32_t seed;              /* Current seed value */
    uint8_t mutation_rate;      /* Probability of mutation (0-127) */
} turing_config_t;

/* Row state: one per drum type */
typedef struct {
    row_mode_t mode;            /* Current sequencing mode */
    uint8_t enabled;            /* Row is active */
    
    /* Mode-specific configuration */
    euclidean_config_t euclidean;
    random_config_t random;
    grids_config_t grids;       /* Issue #189: Grids per-row parameters */
    turing_config_t turing;
    
    /* Current trigger state */
    uint8_t triggered;          /* 1 = triggered this step */
    uint8_t accent;             /* 1 = accent this step */
} row_state_t;

/* Row sequencer: manages all rows */
typedef struct {
    row_state_t rows[10];       /* One per drum type (BD, SD, HH, etc.) */
    uint8_t current_step;       /* Current step in the pattern */
    uint32_t step_counter;      /* Sample counter for step timing */
    uint32_t samples_per_step;  /* Cached: samples per step at current BPM */
    int bpm;                    /* Current tempo */
    
    /* Grids instance (shared across GRIDS mode rows) */
    grids_pattern_generator_t* grids;
    
    /* MIDI input state (for MIDI mode rows) */
    uint8_t midi_trigger[10];   /* MIDI trigger flags per row */
} row_sequencer_t;

/**
 * Initialize row sequencer
 * 
 * @param seq Pointer to sequencer state
 * @param grids Pointer to Grids pattern generator (for GRIDS mode)
 */
void row_seq_init(row_sequencer_t* seq, grids_pattern_generator_t* grids);

/**
 * Set sequencing mode for a row
 * 
 * @param seq Pointer to sequencer state
 * @param row Row index (0-9)
 * @param mode Sequencing mode
 */
void row_seq_set_mode(row_sequencer_t* seq, uint8_t row, row_mode_t mode);

/**
 * Get sequencing mode for a row
 * 
 * @param seq Pointer to sequencer state
 * @param row Row index (0-9)
 * @return Current mode
 */
row_mode_t row_seq_get_mode(const row_sequencer_t* seq, uint8_t row);

/**
 * Enable/disable a row
 * 
 * @param seq Pointer to sequencer state
 * @param row Row index (0-9)
 * @param enabled 1 = enabled, 0 = disabled
 */
void row_seq_set_enabled(row_sequencer_t* seq, uint8_t row, uint8_t enabled);

/**
 * Configure Euclidean rhythm for a row
 * 
 * @param seq Pointer to sequencer state
 * @param row Row index (0-9)
 * @param pulses Number of pulses (1-32)
 */
void row_seq_set_euclidean(row_sequencer_t* seq, uint8_t row, uint8_t pulses);

/**
 * Rotate a Euclidean rhythm without changing its pulse spacing.
 *
 * @param seq Pointer to sequencer state
 * @param row Row index (0-15)
 * @param rotation Number of steps to rotate forward (0-31)
 */
void row_seq_set_euclidean_rotation(row_sequencer_t* seq, uint8_t row, uint8_t rotation);

/**
 * Configure random probability for a row
 * 
 * @param seq Pointer to sequencer state
 * @param row Row index (0-9)
 * @param probability Probability (0-127, higher = more likely)
 */
void row_seq_set_random_prob(row_sequencer_t* seq, uint8_t row, uint8_t probability);

/**
 * Configure Turing machine for a row
 * 
 * @param seq Pointer to sequencer state
 * @param row Row index (0-9)
 * @param seed_length Length of the seed (4-16 bits)
 * @param mutation_rate Mutation probability (0-127)
 */
void row_seq_set_turing(row_sequencer_t* seq, uint8_t row, uint8_t seed_length, uint8_t mutation_rate);

/**
 * Set tempo
 * 
 * @param seq Pointer to sequencer state
 * @param bpm Tempo in BPM (40-300)
 */
void row_seq_set_bpm(row_sequencer_t* seq, int bpm);

/**
 * Signal MIDI input for a row
 * 
 * Call this when a MIDI note arrives for a row in MIDI mode.
 * 
 * @param seq Pointer to sequencer state
 * @param row Row index (0-9)
 */
void row_seq_midi_trigger(row_sequencer_t* seq, uint8_t row);

/**
 * Advance sequencer and generate triggers
 * 
 * Must be called once per audio block. Advances the step counter
 * and generates trigger/accent flags for each row based on its mode.
 * 
 * @param seq Pointer to sequencer state
 * @param num_samples Number of samples in this block
 */
void row_seq_tick(row_sequencer_t* seq, uint32_t num_samples);

/**
 * Get trigger state for a row
 * 
 * @param seq Pointer to sequencer state
 * @param row Row index (0-9)
 * @return 1 if triggered this step, 0 otherwise
 */
uint8_t row_seq_get_trigger(const row_sequencer_t* seq, uint8_t row);

/**
 * Get accent state for a row
 * 
 * @param seq Pointer to sequencer state
 * @param row Row index (0-9)
 * @return 1 if accent this step, 0 otherwise
 */
uint8_t row_seq_get_accent(const row_sequencer_t* seq, uint8_t row);

/**
 * Get current step number
 * 
 * @param seq Pointer to sequencer state
 * @return Current step (0-31)
 */
uint8_t row_seq_get_step(const row_sequencer_t* seq);

/**
 * Generate Euclidean rhythm pattern (Bjorklund algorithm)
 * 
 * Internal function: generates a Euclidean rhythm with the given
 * number of pulses distributed as evenly as possible across steps.
 * 
 * @param config Euclidean configuration
 */
void row_seq_generate_euclidean(euclidean_config_t* config);

/**
 * Generate Turing machine pattern
 * 
 * Internal function: generates a pattern from a seed using cellular automaton rules.
 * 
 * @param config Turing configuration
 */
void row_seq_generate_turing(turing_config_t* config);

#endif /* BR_DRUM_ROW_SEQ_H */