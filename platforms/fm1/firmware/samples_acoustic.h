/* SPDX-License-Identifier: GPL-3.0-only */
/* BR-DRUM FM-1 Embedded Acoustic Drum Samples */

#ifndef SAMPLES_ACOUSTIC_H
#define SAMPLES_ACOUSTIC_H

#include <stdint.h>

/* Sample lengths (in frames, 44.1kHz mono int16) */
extern const int16_t SAMPLE_KICK[];
#define SAMPLE_KICK_LEN 22050      /* 500ms */

extern const int16_t SAMPLE_SNARE[];
#define SAMPLE_SNARE_LEN 13230     /* 300ms */

extern const int16_t SAMPLE_HIHAT_CLOSED[];
#define SAMPLE_HIHAT_CLOSED_LEN 4410   /* 100ms */

#endif /* SAMPLES_ACOUSTIC_H */