/*
 * test_waterer.c – Unit tests for waterer.c (W1, W2).
 *
 * Checks the on and off thresholds and the gap between them, the 5 s safety
 * timeout, the 60 s lockout, and that changed settings are used. Runs on the
 * computer: see run.sh.
 *
 * run.sh builds each test with its own module only, so the settings are
 * filled in here rather than with settings_defaults().
 */
#include "unity.h"
#include "waterer.h"

#define WATER_ON       30
#define WATER_OFF      45
#define TIMEOUT_MS     5000
#define LOCKOUT_MS     60000

#define US_PER_MS      1000
#define CYCLE_US       (100 * US_PER_MS)   /* one ctrl cycle */
#define DRY            10
#define WET            60

static waterer_t w;
static settings_t cfg;

void setUp(void)
{
    cfg.value[SET_WATER_ON] = WATER_ON;
    cfg.value[SET_WATER_OFF] = WATER_OFF;
    cfg.value[SET_WATER_TIMEOUT_MS] = TIMEOUT_MS;
    cfg.value[SET_WATER_LOCKOUT_MS] = LOCKOUT_MS;
    waterer_init(&w);
}
void tearDown(void) {}

static int64_t ms(int64_t ms)
{
    return ms * US_PER_MS;
}

/* Starts watering at time 0, so the tests below can check what comes next. */
static void start_watering(void)
{
    TEST_ASSERT_EQUAL(PUMP_WATERING, waterer_step(&w, DRY, 0, &cfg));
}

static void test_starts_idle_with_the_pump_off(void)
{
    TEST_ASSERT_EQUAL(PUMP_IDLE, w.state);
    TEST_ASSERT_FALSE(waterer_pump_on(&w));
}

static void test_stays_idle_at_and_above_water_on(void)
{
    TEST_ASSERT_EQUAL(PUMP_IDLE, waterer_step(&w, WET, 0, &cfg));
    TEST_ASSERT_EQUAL(PUMP_IDLE, waterer_step(&w, WATER_ON, CYCLE_US, &cfg));
}

static void test_starts_watering_below_water_on(void)
{
    TEST_ASSERT_EQUAL(PUMP_WATERING, waterer_step(&w, WATER_ON - 1, 0, &cfg));
    TEST_ASSERT_TRUE(waterer_pump_on(&w));
}

static void test_keeps_watering_between_the_thresholds(void)
{
    start_watering();
    TEST_ASSERT_EQUAL(PUMP_WATERING, waterer_step(&w, WATER_ON + 5, CYCLE_US, &cfg));
    TEST_ASSERT_EQUAL(PUMP_WATERING, waterer_step(&w, WATER_OFF - 1, 2 * CYCLE_US, &cfg));
}

static void test_stops_watering_at_water_off(void)
{
    start_watering();
    TEST_ASSERT_EQUAL(PUMP_IDLE, waterer_step(&w, WATER_OFF, CYCLE_US, &cfg));
    TEST_ASSERT_FALSE(waterer_pump_on(&w));
}

static void test_stays_idle_between_the_thresholds_after_watering(void)
{
    start_watering();
    waterer_step(&w, WATER_OFF, CYCLE_US, &cfg);
    TEST_ASSERT_EQUAL(PUMP_IDLE, waterer_step(&w, WATER_ON + 5, 2 * CYCLE_US, &cfg));
}

static void test_keeps_watering_just_before_the_timeout(void)
{
    start_watering();
    TEST_ASSERT_EQUAL(PUMP_WATERING, waterer_step(&w, DRY, ms(TIMEOUT_MS) - 1, &cfg));
}

static void test_locks_out_at_the_timeout(void)
{
    start_watering();
    TEST_ASSERT_EQUAL(PUMP_LOCKOUT, waterer_step(&w, DRY, ms(TIMEOUT_MS), &cfg));
    TEST_ASSERT_FALSE(waterer_pump_on(&w));
}

static void test_lockout_ignores_dry_soil_until_it_ends(void)
{
    start_watering();
    waterer_step(&w, DRY, ms(TIMEOUT_MS), &cfg);
    int64_t lockout_end = ms(TIMEOUT_MS) + ms(LOCKOUT_MS);

    TEST_ASSERT_EQUAL(PUMP_LOCKOUT, waterer_step(&w, DRY, lockout_end - 1, &cfg));
    TEST_ASSERT_EQUAL(PUMP_IDLE, waterer_step(&w, DRY, lockout_end, &cfg));
}

static void test_waters_again_after_the_lockout_if_still_dry(void)
{
    start_watering();
    waterer_step(&w, DRY, ms(TIMEOUT_MS), &cfg);
    int64_t lockout_end = ms(TIMEOUT_MS) + ms(LOCKOUT_MS);
    waterer_step(&w, DRY, lockout_end, &cfg);

    TEST_ASSERT_EQUAL(PUMP_WATERING, waterer_step(&w, DRY, lockout_end + CYCLE_US, &cfg));
}

static void test_uses_changed_settings(void)
{
    cfg.value[SET_WATER_ON] = 50;
    cfg.value[SET_WATER_OFF] = 70;

    TEST_ASSERT_EQUAL(PUMP_WATERING, waterer_step(&w, 49, 0, &cfg));
    TEST_ASSERT_EQUAL(PUMP_WATERING, waterer_step(&w, 69, CYCLE_US, &cfg));
    TEST_ASSERT_EQUAL(PUMP_IDLE, waterer_step(&w, 70, 2 * CYCLE_US, &cfg));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_starts_idle_with_the_pump_off);
    RUN_TEST(test_stays_idle_at_and_above_water_on);
    RUN_TEST(test_starts_watering_below_water_on);
    RUN_TEST(test_keeps_watering_between_the_thresholds);
    RUN_TEST(test_stops_watering_at_water_off);
    RUN_TEST(test_stays_idle_between_the_thresholds_after_watering);
    RUN_TEST(test_keeps_watering_just_before_the_timeout);
    RUN_TEST(test_locks_out_at_the_timeout);
    RUN_TEST(test_lockout_ignores_dry_soil_until_it_ends);
    RUN_TEST(test_waters_again_after_the_lockout_if_still_dry);
    RUN_TEST(test_uses_changed_settings);
    return UNITY_END();
}