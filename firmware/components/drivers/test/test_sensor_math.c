/*
 * test_sensor_math.c – Unit tests for sensor_math.c (IO1, IO2).
 *
 * Checks averaging, the 0–100 % mapping in both directions (a moisture
 * sensor reads lower when wet; a light sensor may read higher when bright),
 * clamping and rounding, and the LM35 conversion. Runs on the computer:
 * see run.sh.
 */
#include "unity.h"
#include "sensor_math.h"

/* Made-up calibration values, shaped like the real ones. */
#define DRY     3000   /* moisture: high raw value in air */
#define WET     1000   /* moisture: low raw value in water */
#define DARK    200    /* light: low raw value covered */
#define BRIGHT  3200   /* light: high raw value under a lamp */

void setUp(void) {}
void tearDown(void) {}

static void test_average(void)
{
    int samples[] = { 100, 200, 300, 400 };
    TEST_ASSERT_EQUAL_INT(250, sensor_math_average(samples, 4));
    TEST_ASSERT_EQUAL_INT(0, sensor_math_average(samples, 0));
}

static void test_moisture_ends_and_middle(void)
{
    TEST_ASSERT_EQUAL_UINT8(0, sensor_math_pct(DRY, DRY, WET));
    TEST_ASSERT_EQUAL_UINT8(100, sensor_math_pct(WET, DRY, WET));
    TEST_ASSERT_EQUAL_UINT8(50, sensor_math_pct(2000, DRY, WET));
}

static void test_light_works_the_other_way_round(void)
{
    TEST_ASSERT_EQUAL_UINT8(0, sensor_math_pct(DARK, DARK, BRIGHT));
    TEST_ASSERT_EQUAL_UINT8(100, sensor_math_pct(BRIGHT, DARK, BRIGHT));
    TEST_ASSERT_EQUAL_UINT8(25, sensor_math_pct(950, DARK, BRIGHT));
}

static void test_clamps_outside_the_calibration(void)
{
    TEST_ASSERT_EQUAL_UINT8(0, sensor_math_pct(DRY + 500, DRY, WET));
    TEST_ASSERT_EQUAL_UINT8(100, sensor_math_pct(WET - 500, DRY, WET));
    TEST_ASSERT_EQUAL_UINT8(0, sensor_math_pct(0, DARK, BRIGHT));
    TEST_ASSERT_EQUAL_UINT8(100, sensor_math_pct(4095, DARK, BRIGHT));
}

static void test_rounds_to_the_nearest_percent(void)
{
    /* Each raw step is 1/20 of a percent here: 0–2000 maps to 0–100 %. */
    TEST_ASSERT_EQUAL_UINT8(1, sensor_math_pct(29, 0, 2000));   /* 1.45 % */
    TEST_ASSERT_EQUAL_UINT8(2, sensor_math_pct(31, 0, 2000));   /* 1.55 % */
}

static void test_equal_calibration_gives_zero(void)
{
    TEST_ASSERT_EQUAL_UINT8(0, sensor_math_pct(1500, 1500, 1500));
}

static void test_lm35(void)
{
    TEST_ASSERT_EQUAL_FLOAT(20.0f, sensor_math_lm35_c(200));
    TEST_ASSERT_EQUAL_FLOAT(21.4f, sensor_math_lm35_c(214));
    TEST_ASSERT_EQUAL_FLOAT(0.0f, sensor_math_lm35_c(0));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_average);
    RUN_TEST(test_moisture_ends_and_middle);
    RUN_TEST(test_light_works_the_other_way_round);
    RUN_TEST(test_clamps_outside_the_calibration);
    RUN_TEST(test_rounds_to_the_nearest_percent);
    RUN_TEST(test_equal_calibration_gives_zero);
    RUN_TEST(test_lm35);
    return UNITY_END();
}
