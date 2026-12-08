#include <unity.h>
#include "../../src/skip_check.c"

void setUp(void) {}
void tearDown(void) {}

/* The raw angle for a position in microsteps, from a start angle. */
static uint16_t raw_at(uint16_t raw0, int32_t steps, int8_t sign)
{
    int64_t c = (int64_t)steps * SKIP_COUNTS / SKIP_STEPS_PER_REV;   /* truncated */
    int64_t r = (int64_t)raw0 + sign * c;
    r %= SKIP_COUNTS;
    if (r < 0) r += SKIP_COUNTS;
    return (uint16_t)r;
}

static skip_check_t S;
static int32_t D;

/* Move from 0 to `to` in samples of `step` microsteps. Returns true at the
 * first loss. */
static bool run_tol(uint16_t raw0, int32_t to, int32_t step, int8_t sign, int32_t lose_at,
                    int32_t lose, int32_t tol)
{
    skip_check_start(&S, raw0, 0, tol, sign);
    int32_t dir = to >= 0 ? 1 : -1;
    for (int32_t p = step; p * dir <= to * dir; p += step * dir) {
        int32_t real = p;
        if (lose_at != 0 && p * dir >= lose_at * dir) real -= lose * dir;
        if (skip_check_sample(&S, raw_at(raw0, real, sign), p, &D)) return true;
    }
    return false;
}

static bool run(uint16_t raw0, int32_t to, int32_t step, int8_t sign, int32_t lose_at,
                int32_t lose)
{
    return run_tol(raw0, to, step, sign, lose_at, lose, 32);
}

static void test_wrap_delta_takes_the_short_way(void)
{
    TEST_ASSERT_EQUAL_INT32(10, skip_wrap_delta(4090, 4));
    TEST_ASSERT_EQUAL_INT32(-10, skip_wrap_delta(4, 4090));
    TEST_ASSERT_EQUAL_INT32(0, skip_wrap_delta(1234, 1234));
    TEST_ASSERT_EQUAL_INT32(2047, skip_wrap_delta(0, 2047));
    TEST_ASSERT_EQUAL_INT32(-2048, skip_wrap_delta(0, 2048));
}

static void test_counts_to_steps(void)
{
    TEST_ASSERT_EQUAL_INT32(24000, skip_counts_to_steps(4096));
    TEST_ASSERT_EQUAL_INT32(-24000, skip_counts_to_steps(-4096));
    TEST_ASSERT_EQUAL_INT32(6, skip_counts_to_steps(1));     /* 5.86 */
    TEST_ASSERT_EQUAL_INT32(-6, skip_counts_to_steps(-1));
    TEST_ASSERT_EQUAL_INT32(240000, skip_counts_to_steps(40960));
}

static void test_wraparound_up_with_no_loss(void)
{
    TEST_ASSERT_FALSE(run(4000, 24000, 50, 1, 0, 0));       /* passes 4095 -> 0 */
    TEST_ASSERT_INT32_WITHIN(6, 0, D);
}

static void test_wraparound_down_with_no_loss(void)
{
    TEST_ASSERT_FALSE(run(100, -24000, 50, 1, 0, 0));       /* passes 0 -> 4095 */
    TEST_ASSERT_INT32_WITHIN(6, 0, D);
}

static void test_many_turns_with_no_loss(void)
{
    TEST_ASSERT_FALSE(run(2222, 326400, 100, 1, 0, 0));     /* the full travel, 13.6 turns */
    TEST_ASSERT_INT32_WITHIN(6, 0, D);
    TEST_ASSERT_FALSE(run(2222, -326400, 100, -1, 0, 0));   /* the other sign */
    TEST_ASSERT_INT32_WITHIN(6, 0, D);
}

static void test_the_offset_at_the_start_is_not_a_loss(void)
{
    /* The steps are at 5000 and the angle at 3071 at the start: no relation. */
    skip_check_start(&S, 3071, 5000, 32, 1);
    TEST_ASSERT_FALSE(skip_check_sample(&S, 3071, 5000, &D));
    TEST_ASSERT_EQUAL_INT32(0, D);
    TEST_ASSERT_FALSE(skip_check_sample(&S, raw_at(3071, 6000, 1), 11000, &D));
}

static void test_a_loss_just_below_and_just_above_the_tolerance(void)
{
    /* The tolerance is 32. 5 counts = 29 microsteps, 6 counts = 35. */
    skip_check_start(&S, 1000, 0, 32, 1);
    TEST_ASSERT_FALSE(skip_check_sample(&S, 1000 + 512 - 5, 3000, &D));
    TEST_ASSERT_EQUAL_INT32(-29, D);
    skip_check_start(&S, 1000, 0, 32, 1);
    TEST_ASSERT_TRUE(skip_check_sample(&S, 1000 + 512 - 6, 3000, &D));
    TEST_ASSERT_EQUAL_INT32(-35, D);
}

static void test_losses_of_32_133_and_400_microsteps(void)
{
    /* A motor stall (32), a tooth jump (133 or 400). A tolerance of 26
     * (noise of 1 count + 20) finds the smallest. */
    const int32_t losses[] = { 32, 133, 400 };
    for (int i = 0; i < 3; i++) {
        TEST_ASSERT_TRUE(run_tol(10, 48000, 20, 1, 20000, losses[i], 26));
        TEST_ASSERT_INT32_WITHIN(7, -losses[i], D);
    }
}

static void test_a_loss_in_the_other_direction(void)
{
    TEST_ASSERT_TRUE(run(10, -48000, 20, -1, -20000, 400));
    TEST_ASSERT_INT32_WITHIN(7, 400, D);   /* the output went 400 less far down */
}

static void test_noise_of_one_count_is_not_a_loss(void)
{
    skip_check_start(&S, 2000, 0, 32, 1);
    for (int32_t p = 0; p <= 24000; p += 60) {
        int noise = (p / 60) % 3 - 1;   /* -1, 0, +1 */
        uint16_t r = (uint16_t)((raw_at(2000, p, 1) + noise + SKIP_COUNTS) % SKIP_COUNTS);
        TEST_ASSERT_FALSE(skip_check_sample(&S, r, p, &D));
    }
}

static void test_the_sign_reverses_the_angle(void)
{
    /* With sign -1, the angle goes down when the steps go up. */
    skip_check_start(&S, 2000, 0, 32, -1);
    TEST_ASSERT_FALSE(skip_check_sample(&S, 2000 - 512, 3000, &D));
    /* The wrong sign gives a large difference at once. */
    skip_check_start(&S, 2000, 0, 32, 1);
    TEST_ASSERT_TRUE(skip_check_sample(&S, 2000 - 512, 3000, &D));
}

static void test_the_peak_is_the_largest_difference(void)
{
    skip_check_start(&S, 100, 0, 24000, 1);
    TEST_ASSERT_EQUAL_INT32(0, S.peak);
    /* The steps go 300 with no output movement (a gap), then the output
     * follows: the peak stays at the gap. */
    for (int32_t p = 10; p <= 300; p += 10) (void)skip_check_sample(&S, 100, p, &D);
    TEST_ASSERT_INT32_WITHIN(6, 300, S.peak);
    for (int32_t p = 310; p <= 2000; p += 10)
        (void)skip_check_sample(&S, raw_at(100, p - 300, 1), p, &D);
    TEST_ASSERT_INT32_WITHIN(6, 300, S.peak);
    /* A new start clears it. */
    skip_check_start(&S, 100, 0, 24000, 1);
    TEST_ASSERT_EQUAL_INT32(0, S.peak);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_wrap_delta_takes_the_short_way);
    RUN_TEST(test_counts_to_steps);
    RUN_TEST(test_wraparound_up_with_no_loss);
    RUN_TEST(test_wraparound_down_with_no_loss);
    RUN_TEST(test_many_turns_with_no_loss);
    RUN_TEST(test_the_offset_at_the_start_is_not_a_loss);
    RUN_TEST(test_a_loss_just_below_and_just_above_the_tolerance);
    RUN_TEST(test_losses_of_32_133_and_400_microsteps);
    RUN_TEST(test_a_loss_in_the_other_direction);
    RUN_TEST(test_noise_of_one_count_is_not_a_loss);
    RUN_TEST(test_the_sign_reverses_the_angle);
    RUN_TEST(test_the_peak_is_the_largest_difference);
    return UNITY_END();
}
