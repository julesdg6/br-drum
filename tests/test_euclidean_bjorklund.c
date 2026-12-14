#include <stdio.h>
#include "row_sequencer.h"

void grids_tick(grids_pattern_generator_t* gen) { (void)gen; }
uint8_t grids_get_triggers(const grids_pattern_generator_t* gen) { (void)gen; return 0; }
uint8_t grids_get_accents(const grids_pattern_generator_t* gen) { (void)gen; return 0; }

static int count_pulses(const uint8_t* pattern)
{
    int count = 0;
    for (int i = 0; i < ROW_SEQ_MAX_STEPS; i++) {
        count += pattern[i] != 0;
    }
    return count;
}

int main(void)
{
    static const uint8_t expected_5_of_32[ROW_SEQ_MAX_STEPS] = {
        0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0,
        0, 0, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1
    };
    row_sequencer_t seq;
    uint8_t canonical[ROW_SEQ_MAX_STEPS];
    int i;

    row_seq_init(&seq, NULL);
    row_seq_set_euclidean(&seq, 0, 5);
    for (i = 0; i < ROW_SEQ_MAX_STEPS; i++) {
        canonical[i] = seq.rows[0].euclidean.pattern[i];
        if (canonical[i] != expected_5_of_32[i]) {
            fprintf(stderr, "canonical 5/32 mismatch at step %d\n", i);
            return 1;
        }
    }
    if (count_pulses(canonical) != 5) {
        fprintf(stderr, "canonical pulse count mismatch\n");
        return 1;
    }

    row_seq_set_euclidean_rotation(&seq, 0, 7);
    for (i = 0; i < ROW_SEQ_MAX_STEPS; i++) {
        if (seq.rows[0].euclidean.pattern[(i + 7) % ROW_SEQ_MAX_STEPS] != canonical[i]) {
            fprintf(stderr, "rotation mismatch at step %d\n", i);
            return 1;
        }
    }
    if (count_pulses(seq.rows[0].euclidean.pattern) != 5) {
        fprintf(stderr, "rotation changed pulse count\n");
        return 1;
    }

    seq.rows[0].euclidean.pulses = 0;
    row_seq_generate_euclidean(&seq.rows[0].euclidean);
    if (count_pulses(seq.rows[0].euclidean.pattern) != 0) {
        fprintf(stderr, "zero pulses did not clear pattern\n");
        return 1;
    }

    seq.rows[0].euclidean.pulses = ROW_SEQ_MAX_STEPS + 1;
    row_seq_generate_euclidean(&seq.rows[0].euclidean);
    if (count_pulses(seq.rows[0].euclidean.pattern) != 0) {
        fprintf(stderr, "too many pulses did not clear pattern\n");
        return 1;
    }

    return 0;
}
