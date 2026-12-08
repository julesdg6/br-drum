/**
 * BR-DRUM Grids Pattern Generator Implementation
 * 
 * Mutable Instruments Grids-inspired pattern generation with XY map interpolation.
 * Fixed-point implementation for embedded systems (no float, no malloc).
 */

#include "grids.h"

/* Simple LFSR for deterministic randomness */
static uint32_t grids_prng_next(uint32_t* state)
{
    /* 16-bit LFSR with taps at 16, 14, 13, 11 */
    uint32_t bit = ((*state >> 0) ^ (*state >> 2) ^ (*state >> 3) ^ (*state >> 5)) & 1u;
    *state = (*state >> 1) | (bit << 15);
    return *state;
}

void grids_init(grids_pattern_generator_t* gen)
{
    uint8_t i, j, step, part;
    
    /* Initialize state */
    gen->x = 64;  /* Center of map */
    gen->y = 64;
    gen->randomness = 0;
    gen->current_step = 0;
    gen->trigger_state = 0;
    gen->accent_state = 0;
    gen->prng_state = 0xACE1u;  /* Non-zero seed */
    
    /* Default density: moderate for all parts */
    gen->density[GRIDS_PART_BD] = 80;
    gen->density[GRIDS_PART_SD] = 70;
    gen->density[GRIDS_PART_HH] = 60;
    
    /* Generate default patterns */
    grids_generate_default_patterns(gen);
}

void grids_generate_default_patterns(grids_pattern_generator_t* gen)
{
    uint8_t i, j, step, part;
    
    for (i = 0; i < GRIDS_MAP_SIZE; i++) {
        for (j = 0; j < GRIDS_MAP_SIZE; j++) {
            grids_node_t* node = &gen->map[i][j];
            
            /* Density based on position: lower-left = sparse, upper-right = dense */
            uint8_t density = (i + j) * 255 / ((GRIDS_MAP_SIZE - 1) * 2);
            
            for (step = 0; step < GRIDS_STEPS_PER_PATTERN; step++) {
                /* BD: kick on beats 1 and 3, more frequent in dense patterns */
                if (step % 8 == 0) {
                    node->steps[step][GRIDS_PART_BD] = 200 + (density >> 2);
                } else if (density > 128 && step % 4 == 0) {
                    node->steps[step][GRIDS_PART_BD] = 180;
                } else {
                    node->steps[step][GRIDS_PART_BD] = 0;
                }
                
                /* SD: snare on backbeat (2 and 4), more fills in dense patterns */
                if (step % 8 == 4) {
                    node->steps[step][GRIDS_PART_SD] = 190 + (density >> 3);
                } else if (density > 160 && step % 8 == 12) {
                    node->steps[step][GRIDS_PART_SD] = 170;
                } else {
                    node->steps[step][GRIDS_PART_SD] = 0;
                }
                
                /* HH: hi-hat on eighth notes, sixteenths in dense patterns */
                if (step % 2 == 0) {
                    node->steps[step][GRIDS_PART_HH] = 120 + (density >> 3);
                } else if (density > 192) {
                    node->steps[step][GRIDS_PART_HH] = 100;
                } else {
                    node->steps[step][GRIDS_PART_HH] = 0;
                }
            }
        }
    }
}

void grids_set_xy(grids_pattern_generator_t* gen, uint8_t x, uint8_t y)
{
    gen->x = x;
    gen->y = y;
}

void grids_get_xy(const grids_pattern_generator_t* gen, uint8_t* x, uint8_t* y)
{
    *x = gen->x;
    *y = gen->y;
}

void grids_set_density(grids_pattern_generator_t* gen, uint8_t part, uint8_t density)
{
    if (part < GRIDS_NUM_PARTS) {
        gen->density[part] = density;
    }
}

void grids_set_randomness(grids_pattern_generator_t* gen, uint8_t randomness)
{
    gen->randomness = randomness > GRIDS_MAX_RANDOMNESS ? GRIDS_MAX_RANDOMNESS : randomness;
}

uint8_t grids_read_map(const grids_pattern_generator_t* gen, uint8_t step, uint8_t part)
{
    /* Convert 0-127 XY to map coordinates (0 to GRIDS_MAP_SIZE-1) */
    uint8_t map_x = (gen->x * (GRIDS_MAP_SIZE - 1)) / 127;
    uint8_t map_y = (gen->y * (GRIDS_MAP_SIZE - 1)) / 127;
    
    /* Get the four surrounding nodes */
    uint8_t i = map_x;
    uint8_t j = map_y;
    uint8_t i1 = (i + 1 < GRIDS_MAP_SIZE) ? i + 1 : i;
    uint8_t j1 = (j + 1 < GRIDS_MAP_SIZE) ? j + 1 : j;
    
    /* Bilinear interpolation weights (fixed-point, Q7) */
    uint8_t fx = ((gen->x * (GRIDS_MAP_SIZE - 1)) & 0x7F) >> 1;  /* Fractional part */
    uint8_t fy = ((gen->y * (GRIDS_MAP_SIZE - 1)) & 0x7F) >> 1;
    
    /* Read values from four corners */
    uint8_t a = gen->map[i][j].steps[step][part];
    uint8_t b = gen->map[i1][j].steps[step][part];
    uint8_t c = gen->map[i][j1].steps[step][part];
    uint8_t d = gen->map[i1][j1].steps[step][part];
    
    /* Bilinear interpolation: a*(1-fx)*(1-fy) + b*fx*(1-fy) + c*(1-fx)*fy + d*fx*fy */
    uint16_t ab = a * (128 - fx) + b * fx;
    uint16_t cd = c * (128 - fx) + d * fx;
    uint16_t result = (ab * (128 - fy) + cd * fy) >> 7;
    
    return (uint8_t)(result > 255 ? 255 : result);
}

void grids_tick(grids_pattern_generator_t* gen)
{
    uint8_t part;
    uint8_t trigger_mask = 0;
    uint8_t accent_mask = 0;
    
    /* Evaluate each part at the current step */
    for (part = 0; part < GRIDS_NUM_PARTS; part++) {
        uint8_t level = grids_read_map(gen, gen->current_step, part);
        
        /* Apply randomness/perturbation */
        if (gen->randomness > 0) {
            uint8_t perturbation = (grids_prng_next(&gen->prng_state) & GRIDS_MAX_RANDOMNESS);
            perturbation = (perturbation * gen->randomness) >> 6;  /* Scale to randomness level */
            
            if (level < 255 - perturbation) {
                level += perturbation;
            } else {
                level = 255;
            }
        }
        
        /* Check threshold: density controls the trigger point */
        uint8_t threshold = 128 - gen->density[part];  /* Higher density = lower threshold */
        
        if (level > threshold) {
            trigger_mask |= (1u << part);
            
            /* Accents on high velocity */
            if (level > 192) {
                accent_mask |= (1u << part);
            }
        }
    }
    
    gen->trigger_state = trigger_mask;
    gen->accent_state = accent_mask;
    
    /* Advance to next step */
    gen->current_step = (gen->current_step + 1) % GRIDS_STEPS_PER_PATTERN;
}

uint8_t grids_get_triggers(const grids_pattern_generator_t* gen)
{
    return gen->trigger_state;
}

uint8_t grids_get_accents(const grids_pattern_generator_t* gen)
{
    return gen->accent_state;
}

uint8_t grids_get_step(const grids_pattern_generator_t* gen)
{
    return gen->current_step;
}