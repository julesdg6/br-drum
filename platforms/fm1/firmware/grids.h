/**
 * BR-DRUM Grids Pattern Generator
 * 
 * Mutable Instruments Grids-inspired pattern generation with XY map interpolation.
 * Fixed-point implementation for embedded systems (no float, no malloc).
 */

#ifndef BR_DRUM_GRIDS_H
#define BR_DRUM_GRIDS_H

#include <stdint.h>

/* Grids configuration */
#define GRIDS_MAP_SIZE 5              /* 5x5 grid of pattern nodes */
#define GRIDS_STEPS_PER_PATTERN 32    /* 32 steps per pattern (like real Grids) */
#define GRIDS_NUM_PARTS 3             /* BD, SD, HH (3 parts) */
#define GRIDS_MAX_RANDOMNESS 64       /* Max randomness/perturbation level */

/* Drum part indices */
enum {
    GRIDS_PART_BD = 0,                /* Bass drum */
    GRIDS_PART_SD = 1,                /* Snare drum */
    GRIDS_PART_HH = 2                 /* Hi-hat */
};

/**
 * Grids pattern node
 * 
 * Each node contains a 32-step pattern for 3 parts (BD, SD, HH).
 * Values are velocity levels (0-255), where >128 triggers and >192 accents.
 */
typedef struct {
    uint8_t steps[GRIDS_STEPS_PER_PATTERN][GRIDS_NUM_PARTS];
} grids_node_t;

/**
 * Grids pattern generator state
 */
typedef struct {
    /* XY map: 5x5 grid of pattern nodes */
    grids_node_t map[GRIDS_MAP_SIZE][GRIDS_MAP_SIZE];
    
    /* Current position on the map (0-127, like MIDI CC) */
    uint8_t x;
    uint8_t y;
    
    /* Density control per part (0-127, threshold for triggering) */
    uint8_t density[GRIDS_NUM_PARTS];
    
    /* Randomness/perturbation (0-64) */
    uint8_t randomness;
    
    /* Current step in the pattern */
    uint8_t current_step;
    
    /* Trigger state: bitmask of parts that triggered this step */
    uint8_t trigger_state;
    
    /* Accent state: bitmask of parts that should accent */
    uint8_t accent_state;
    
    /* PRNG state for randomness */
    uint32_t prng_state;
} grids_pattern_generator_t;

/**
 * Initialize the Grids pattern generator
 * 
 * @param gen Pointer to generator state
 */
void grids_init(grids_pattern_generator_t* gen);

/**
 * Generate default drum patterns for all map nodes
 * 
 * Creates synthetic patterns based on position in the map.
 * Lower-left = sparse, upper-right = dense.
 * 
 * @param gen Pointer to generator state
 */
void grids_generate_default_patterns(grids_pattern_generator_t* gen);

/**
 * Set XY position on the map
 * 
 * @param gen Pointer to generator state
 * @param x X coordinate (0-127)
 * @param y Y coordinate (0-127)
 */
void grids_set_xy(grids_pattern_generator_t* gen, uint8_t x, uint8_t y);

/**
 * Get current XY position
 * 
 * @param gen Pointer to generator state
 * @param x Output: X coordinate (0-127)
 * @param y Output: Y coordinate (0-127)
 */
void grids_get_xy(const grids_pattern_generator_t* gen, uint8_t* x, uint8_t* y);

/**
 * Set density for a part
 * 
 * Density controls the threshold for triggering. Higher density = more triggers.
 * 
 * @param gen Pointer to generator state
 * @param part Part index (GRIDS_PART_BD, GRIDS_PART_SD, GRIDS_PART_HH)
 * @param density Density level (0-127)
 */
void grids_set_density(grids_pattern_generator_t* gen, uint8_t part, uint8_t density);

/**
 * Set randomness/perturbation amount
 * 
 * Randomness adds variation to the pattern. Higher values = more variation.
 * 
 * @param gen Pointer to generator state
 * @param randomness Randomness level (0-64)
 */
void grids_set_randomness(grids_pattern_generator_t* gen, uint8_t randomness);

/**
 * Advance to the next step and evaluate triggers
 * 
 * Must be called once per step (at the sequencer's step rate).
 * Updates trigger_state and accent_state based on current XY position.
 * 
 * @param gen Pointer to generator state
 */
void grids_tick(grids_pattern_generator_t* gen);

/**
 * Get trigger state for current step
 * 
 * @param gen Pointer to generator state
 * @return Bitmask: bit 0 = BD, bit 1 = SD, bit 2 = HH (1 = triggered)
 */
uint8_t grids_get_triggers(const grids_pattern_generator_t* gen);

/**
 * Get accent state for current step
 * 
 * @param gen Pointer to generator state
 * @return Bitmask: bit 0 = BD, bit 1 = SD, bit 2 = HH (1 = accent)
 */
uint8_t grids_get_accents(const grids_pattern_generator_t* gen);

/**
 * Get current step number
 * 
 * @param gen Pointer to generator state
 * @return Current step (0-31)
 */
uint8_t grids_get_step(const grids_pattern_generator_t* gen);

/**
 * Read interpolated drum map value at a given position
 * 
 * Internal function: performs bilinear interpolation between the four
 * surrounding map nodes based on XY position.
 * 
 * @param gen Pointer to generator state
 * @param step Step number (0-31)
 * @param part Part index (0-2)
 * @return Interpolated velocity level (0-255)
 */
uint8_t grids_read_map(const grids_pattern_generator_t* gen, uint8_t step, uint8_t part);

#endif /* BR_DRUM_GRIDS_H */