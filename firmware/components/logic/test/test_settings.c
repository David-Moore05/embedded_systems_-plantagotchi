/*
 * test_settings.c – Unit tests for settings.c (PB4, W1, W2).
 *
 * Checks the starting values, finding settings by name, the range checks and
 * that water_on must stay below water_off. Runs on the computer: see run.sh.
 */
#include <string.h>
#include "unity.h"
#include "settings.h"

#define ERR_LEN 64

static settings_t s;
static char err[ERR_LEN];

void setUp(void)
{
    settings_defaults(&s);
    memset(err, 0, sizeof err);
}
void tearDown(void) {}

static void test_defaults_match_the_requirements(void)
{
    TEST_ASSERT_EQUAL_INT32(1000, s.value[SET_PERIOD_MS]);
    TEST_ASSERT_EQUAL_INT32(30, s.value[SET_WATER_ON]);
    TEST_ASSERT_EQUAL_INT32(45, s.value[SET_WATER_OFF]);
    TEST_ASSERT_EQUAL_INT32(5000, s.value[SET_WATER_TIMEOUT_MS]);
    TEST_ASSERT_EQUAL_INT32(60000, s.value[SET_WATER_LOCKOUT_MS]);
}

static void test_find_and_name_agree_for_every_setting(void)
{
    for (int i = 0; i < SET_COUNT; i++) {
        setting_id_t id;
        TEST_ASSERT_TRUE(settings_find(settings_name((setting_id_t)i), &id));
        TEST_ASSERT_EQUAL_INT(i, id);
    }
}

static void test_find_refuses_unknown_names(void)
{
    setting_id_t id;
    TEST_ASSERT_FALSE(settings_find("water", &id));
    TEST_ASSERT_FALSE(settings_find("WATER_ON", &id));
    TEST_ASSERT_FALSE(settings_find("", &id));
}

static void test_set_in_range(void)
{
    TEST_ASSERT_TRUE(settings_set(&s, SET_PERIOD_MS, 2000, err, sizeof err));
    TEST_ASSERT_EQUAL_INT32(2000, s.value[SET_PERIOD_MS]);
}

static void test_set_accepts_the_range_edges(void)
{
    TEST_ASSERT_TRUE(settings_set(&s, SET_PERIOD_MS, 500, err, sizeof err));
    TEST_ASSERT_TRUE(settings_set(&s, SET_PERIOD_MS, 60000, err, sizeof err));
}

static void test_set_refuses_out_of_range_and_keeps_the_old_value(void)
{
    TEST_ASSERT_FALSE(settings_set(&s, SET_PERIOD_MS, 499, err, sizeof err));
    TEST_ASSERT_EQUAL_STRING("period must be 500 to 60000", err);
    TEST_ASSERT_FALSE(settings_set(&s, SET_PERIOD_MS, 60001, err, sizeof err));
    TEST_ASSERT_EQUAL_INT32(1000, s.value[SET_PERIOD_MS]);
}

static void test_water_on_must_stay_below_water_off(void)
{
    TEST_ASSERT_FALSE(settings_set(&s, SET_WATER_ON, 45, err, sizeof err));
    TEST_ASSERT_EQUAL_STRING("water_on must be below water_off", err);
    TEST_ASSERT_FALSE(settings_set(&s, SET_WATER_OFF, 30, err, sizeof err));
    TEST_ASSERT_EQUAL_INT32(30, s.value[SET_WATER_ON]);
    TEST_ASSERT_EQUAL_INT32(45, s.value[SET_WATER_OFF]);

    TEST_ASSERT_TRUE(settings_set(&s, SET_WATER_ON, 44, err, sizeof err));
    TEST_ASSERT_TRUE(settings_set(&s, SET_WATER_OFF, 60, err, sizeof err));
}

static void test_short_error_buffer_is_cut_not_overrun(void)
{
    char tiny[8] = { 0 };
    TEST_ASSERT_FALSE(settings_set(&s, SET_PERIOD_MS, 1, tiny, sizeof tiny));
    TEST_ASSERT_EQUAL_STRING("period ", tiny);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_defaults_match_the_requirements);
    RUN_TEST(test_find_and_name_agree_for_every_setting);
    RUN_TEST(test_find_refuses_unknown_names);
    RUN_TEST(test_set_in_range);
    RUN_TEST(test_set_accepts_the_range_edges);
    RUN_TEST(test_set_refuses_out_of_range_and_keeps_the_old_value);
    RUN_TEST(test_water_on_must_stay_below_water_off);
    RUN_TEST(test_short_error_buffer_is_cut_not_overrun);
    return UNITY_END();
}
