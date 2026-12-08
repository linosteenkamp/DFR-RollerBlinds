/**
 * @file skip_check.c
 * @brief Lost-step detection of the test rig (pure). Refer to skip_check.h.
 */
#include "skip_check.h"

int32_t skip_wrap_delta(uint16_t raw_a, uint16_t raw_b)
{
    int32_t d = ((int32_t)(raw_b & 0x0FFF) - (int32_t)(raw_a & 0x0FFF)) % SKIP_COUNTS;
    if (d >= SKIP_COUNTS / 2)  d -= SKIP_COUNTS;
    if (d < -SKIP_COUNTS / 2)  d += SKIP_COUNTS;
    return d;
}

int32_t skip_counts_to_steps(int32_t counts)
{
    int64_t n = (int64_t)counts * SKIP_STEPS_PER_REV;
    /* Round to the nearest, also for negative values. */
    int64_t q = n >= 0 ? (n + SKIP_COUNTS / 2) / SKIP_COUNTS
                       : -((-n + SKIP_COUNTS / 2) / SKIP_COUNTS);
    return (int32_t)q;
}

void skip_check_start(skip_check_t *s, uint16_t raw, int32_t steps,
                      int32_t tolerance, int8_t sign)
{
    s->start_steps  = steps;
    s->last_raw     = raw & 0x0FFF;
    s->turns_counts = 0;
    s->tolerance    = tolerance;
    s->sign         = sign < 0 ? -1 : 1;
    s->peak         = 0;
}

bool skip_check_sample(skip_check_t *s, uint16_t raw, int32_t steps, int32_t *diff)
{
    s->turns_counts += skip_wrap_delta(s->last_raw, raw);
    s->last_raw = raw & 0x0FFF;
    int32_t by_angle = s->sign * skip_counts_to_steps(s->turns_counts);
    int32_t by_steps = steps - s->start_steps;
    *diff = by_angle - by_steps;
    int32_t mag = *diff < 0 ? -*diff : *diff;
    if (mag > s->peak) s->peak = mag;
    return mag > s->tolerance;
}
