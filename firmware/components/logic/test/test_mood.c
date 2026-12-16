/*
 * test_mood.c – Unit tests for mood.c (PB1–PB3).
 *
 * Checks every rule and its edges, that the first match wins, the order of
 * the Sad reasons, and the 3-unit hysteresis when the plant gets better.
 * Runs on the computer: see run.sh.
 */
#include "unity.h"
#include "mood.h"

/* A reading in the middle of every Happy band. */
#define GOOD_M  55
#define GOOD_L  60
#define GOOD_T  21.0f

static mood_state_t s;
static reason_t reason;

void setUp(void)
{
    mood_init(&s);
    reason = REASON_NONE;
}
void tearDown(void) {}

/* Feeds one reading to mood_update and returns the mood. */
static mood_t feed(uint8_t moisture, uint8_t light, float temp)
{
    reading_t r = { .moisture_pct = moisture, .light_pct = light, .temp_c = temp };
    return mood_update(&s, &r, &reason);
}

static void assert_sad(reason_t expected, mood_t mood)
{
    TEST_ASSERT_EQUAL(MOOD_SAD, mood);
    TEST_ASSERT_EQUAL(expected, reason);
}

/* ---- Starting state and Happy ---- */

static void test_starts_happy_with_no_reason(void)
{
    TEST_ASSERT_EQUAL(MOOD_HAPPY, s.mood);
    TEST_ASSERT_EQUAL(REASON_NONE, s.reason);
}

static void test_happy_in_the_middle_of_every_band(void)
{
    TEST_ASSERT_EQUAL(MOOD_HAPPY, feed(GOOD_M, GOOD_L, GOOD_T));
    TEST_ASSERT_EQUAL(REASON_NONE, reason);
}

static void test_happy_at_the_edges_of_its_bands(void)
{
    TEST_ASSERT_EQUAL(MOOD_HAPPY, feed(40, 30, 16.0f));
    TEST_ASSERT_EQUAL(MOOD_HAPPY, feed(70, 90, 30.0f));
}

/* ---- Each rule on its own ---- */

static void test_each_sad_reason(void)
{
    assert_sad(REASON_THIRSTY, feed(24, GOOD_L, GOOD_T));
    assert_sad(REASON_SOGGY,   feed(81, GOOD_L, GOOD_T));
    assert_sad(REASON_HOT,     feed(GOOD_M, GOOD_L, 33.5f));
    assert_sad(REASON_COLD,    feed(GOOD_M, GOOD_L, 11.5f));
    assert_sad(REASON_DARK,    feed(GOOD_M, 14, GOOD_T));
}

static void test_dead(void)
{
    TEST_ASSERT_EQUAL(MOOD_DEAD, feed(9, GOOD_L, GOOD_T));
    setUp();
    TEST_ASSERT_EQUAL(MOOD_DEAD, feed(GOOD_M, GOOD_L, 4.5f));
    setUp();
    TEST_ASSERT_EQUAL(MOOD_DEAD, feed(GOOD_M, GOOD_L, 38.0f));
    TEST_ASSERT_EQUAL(REASON_NONE, reason);
}

static void test_light_has_no_upper_limit(void)
{
    TEST_ASSERT_EQUAL(MOOD_HAPPY, feed(GOOD_M, 100, GOOD_T));
    TEST_ASSERT_EQUAL(REASON_NONE, reason);
}

static void test_just_below_38_degrees_is_hot_not_dead(void)
{
    assert_sad(REASON_HOT, feed(GOOD_M, GOOD_L, 37.9f));
}

static void test_okay_just_outside_each_happy_band(void)
{
    TEST_ASSERT_EQUAL(MOOD_OKAY, feed(39, GOOD_L, GOOD_T));
    setUp();
    TEST_ASSERT_EQUAL(MOOD_OKAY, feed(71, GOOD_L, GOOD_T));
    setUp();
    TEST_ASSERT_EQUAL(MOOD_OKAY, feed(GOOD_M, 29, GOOD_T));
    setUp();
    TEST_ASSERT_EQUAL(MOOD_OKAY, feed(GOOD_M, GOOD_L, 15.5f));
    setUp();
    TEST_ASSERT_EQUAL(MOOD_OKAY, feed(GOOD_M, GOOD_L, 30.5f));
}

/* ---- First match wins (PB1) and the order of Sad reasons (PB3) ---- */

static void test_dead_beats_sad(void)
{
    TEST_ASSERT_EQUAL(MOOD_DEAD, feed(5, 10, GOOD_T));
    TEST_ASSERT_EQUAL(REASON_NONE, reason);
}

static void test_sad_beats_okay(void)
{
    assert_sad(REASON_DARK, feed(35, 10, GOOD_T));
}

static void test_most_urgent_sad_reason_wins(void)
{
    assert_sad(REASON_THIRSTY, feed(20, 10, 34.0f));   /* thirsty, hot and dark */
    setUp();
    assert_sad(REASON_SOGGY, feed(85, 10, 34.0f));     /* soggy, hot and dark */
    setUp();
    assert_sad(REASON_HOT, feed(GOOD_M, 10, 34.0f));   /* hot and dark */
    setUp();
    assert_sad(REASON_COLD, feed(GOOD_M, 10, 11.0f));  /* cold and dark */
}

static void test_a_more_urgent_reason_takes_over_at_once(void)
{
    assert_sad(REASON_HOT, feed(GOOD_M, GOOD_L, 34.0f));
    assert_sad(REASON_THIRSTY, feed(24, GOOD_L, 34.0f));
}

/* ---- Hysteresis (PB2) ---- */

static void test_getting_worse_happens_at_once(void)
{
    TEST_ASSERT_EQUAL(MOOD_HAPPY, feed(40, GOOD_L, GOOD_T));
    TEST_ASSERT_EQUAL(MOOD_OKAY, feed(39, GOOD_L, GOOD_T));
    assert_sad(REASON_THIRSTY, feed(24, GOOD_L, GOOD_T));
    TEST_ASSERT_EQUAL(MOOD_DEAD, feed(9, GOOD_L, GOOD_T));
}

static void test_thirsty_clears_only_3_past_the_limit(void)
{
    assert_sad(REASON_THIRSTY, feed(24, GOOD_L, GOOD_T));
    assert_sad(REASON_THIRSTY, feed(25, GOOD_L, GOOD_T));
    assert_sad(REASON_THIRSTY, feed(27, GOOD_L, GOOD_T));
    TEST_ASSERT_EQUAL(MOOD_OKAY, feed(28, GOOD_L, GOOD_T));
}

static void test_okay_turns_happy_only_3_past_the_limit(void)
{
    TEST_ASSERT_EQUAL(MOOD_OKAY, feed(39, GOOD_L, GOOD_T));
    TEST_ASSERT_EQUAL(MOOD_OKAY, feed(42, GOOD_L, GOOD_T));
    TEST_ASSERT_EQUAL(MOOD_HAPPY, feed(43, GOOD_L, GOOD_T));
}

static void test_dead_clears_only_3_past_the_limit(void)
{
    TEST_ASSERT_EQUAL(MOOD_DEAD, feed(9, GOOD_L, GOOD_T));
    TEST_ASSERT_EQUAL(MOOD_DEAD, feed(12, GOOD_L, GOOD_T));
    assert_sad(REASON_THIRSTY, feed(13, GOOD_L, GOOD_T));
}

static void test_hot_clears_only_3_below_the_limit(void)
{
    assert_sad(REASON_HOT, feed(GOOD_M, GOOD_L, 33.5f));
    assert_sad(REASON_HOT, feed(GOOD_M, GOOD_L, 30.5f));
    TEST_ASSERT_EQUAL(MOOD_HAPPY, feed(GOOD_M, GOOD_L, 30.0f));
}

static void test_sad_margin_applies_only_to_the_current_reason(void)
{
    assert_sad(REASON_THIRSTY, feed(24, GOOD_L, GOOD_T));
    assert_sad(REASON_THIRSTY, feed(26, GOOD_L, 32.0f));   /* still in thirsty's margin */
    TEST_ASSERT_EQUAL(MOOD_OKAY, feed(30, GOOD_L, 32.0f)); /* 32 °C was never HOT */
}

static void test_reason_is_cleared_when_no_longer_sad(void)
{
    assert_sad(REASON_THIRSTY, feed(24, GOOD_L, GOOD_T));
    TEST_ASSERT_EQUAL(MOOD_HAPPY, feed(GOOD_M, GOOD_L, GOOD_T));
    TEST_ASSERT_EQUAL(REASON_NONE, reason);
    TEST_ASSERT_EQUAL(REASON_NONE, s.reason);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_starts_happy_with_no_reason);
    RUN_TEST(test_happy_in_the_middle_of_every_band);
    RUN_TEST(test_happy_at_the_edges_of_its_bands);
    RUN_TEST(test_each_sad_reason);
    RUN_TEST(test_dead);
    RUN_TEST(test_light_has_no_upper_limit);
    RUN_TEST(test_just_below_38_degrees_is_hot_not_dead);
    RUN_TEST(test_okay_just_outside_each_happy_band);
    RUN_TEST(test_dead_beats_sad);
    RUN_TEST(test_sad_beats_okay);
    RUN_TEST(test_most_urgent_sad_reason_wins);
    RUN_TEST(test_a_more_urgent_reason_takes_over_at_once);
    RUN_TEST(test_getting_worse_happens_at_once);
    RUN_TEST(test_thirsty_clears_only_3_past_the_limit);
    RUN_TEST(test_okay_turns_happy_only_3_past_the_limit);
    RUN_TEST(test_dead_clears_only_3_past_the_limit);
    RUN_TEST(test_hot_clears_only_3_below_the_limit);
    RUN_TEST(test_sad_margin_applies_only_to_the_current_reason);
    RUN_TEST(test_reason_is_cleared_when_no_longer_sad);
    return UNITY_END();
}