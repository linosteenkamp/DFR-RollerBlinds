#ifndef SKIP_CHECK_H
#define SKIP_CHECK_H

/* Lost-step detection of the test rig (pure). It compares the AS5600 angle
 * of the output with the step count during one move.
 *
 *   - The AS5600 gives 4096 counts for each output revolution. The
 *     reduction gives 24 000 microsteps for each output revolution. Thus
 *     one count = 375/64 = 5.86 microsteps.
 *   - It counts the angle over many turns: each sample adds the change
 *     from the last sample, with the 4096-count wraparound. This is
 *     correct while the output turns less than half a revolution between
 *     two samples (the sampler reads at 1 kHz; the top speed is about
 *     1 revolution each second).
 *   - The first sample of a move sets the offset, so that the constant
 *     play in the spline does not count as a loss.
 *   - A difference larger than the tolerance is a loss. The module makes
 *     no other decision.
 *   - It keeps the largest difference of the move (the peak). The baseline
 *     step uses it for the normal difference. After a reversal with no
 *     load, the peak of a slow move is the backlash: the steps turn the
 *     motor through the gap before the output moves.
 *
 * Only the sampler task uses one instance. */

#include <stdbool.h>
#include <stdint.h>

#define SKIP_COUNTS          4096    /* AS5600 counts for each output revolution */
#define SKIP_STEPS_PER_REV   24000   /* microsteps for each output revolution */

typedef struct {
    int32_t  start_steps;  /* the step count at the first sample */
    uint16_t last_raw;     /* the last angle, 0..4095 */
    int32_t  turns_counts; /* the angle change since the first sample, in counts */
    int32_t  tolerance;    /* microsteps */
    int8_t   sign;         /* +1: the angle increases with +steps; -1: it decreases */
    int32_t  peak;         /* the largest |difference| since the first sample, microsteps */
} skip_check_t;

/* Start a move: raw and steps are the first sample. */
void skip_check_start(skip_check_t *s, uint16_t raw, int32_t steps,
                      int32_t tolerance, int8_t sign);

/* Add one sample. *diff is the difference in microsteps: the movement
 * that the angle shows, less the movement that the steps give. A negative
 * value means that the output turned less than the steps. Returns true
 * when |*diff| is larger than the tolerance. */
bool skip_check_sample(skip_check_t *s, uint16_t raw, int32_t steps, int32_t *diff);

/* The change from raw_a to raw_b in counts, -2048..2047 (the short way). */
int32_t skip_wrap_delta(uint16_t raw_a, uint16_t raw_b);

/* Counts to microsteps, rounded to the nearest. */
int32_t skip_counts_to_steps(int32_t counts);

#endif /* SKIP_CHECK_H */
