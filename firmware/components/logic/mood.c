/*
 * mood.c – Works out the plant's mood from a reading (PB1–PB3).
 *
 * Used by the ctrl task, which calls mood_update() once every control cycle.
 *
 * The rules are checked in order and the first match wins (PB1):
 *   Dead  → Sad (most urgent reason first, PB3) → Okay → Happy
 *
 * Hysteresis (PB2): getting worse happens as soon as a reading crosses a
 * limit, but getting better needs the reading to move MOOD_HYSTERESIS past
 * it. For example, THIRSTY starts below 25 % and only clears at 28 %. While
 * the plant is Dead or Okay, all of that mood's limits get the margin; while
 * it is Sad, only the limit for the current reason does.
 *
 * The thresholds are fixed here, not settings (PB4). They are starting
 * values from docs/04-requirements.md, to tune after calibration. The
 * temperature limits are set warm because the LM35 sits in the case next to
 * the board and screen, so it reads a few degrees above the room.
 * Plain C, no FreeRTOS or ESP-IDF.
 */
#include <stdbool.h>
#include "mood.h"

#define MOOD_HYSTERESIS 3

/* Dead */
#define DEAD_MOISTURE_BELOW   10
#define DEAD_TEMP_BELOW       5
#define DEAD_TEMP_FROM        38   /* dead at this temperature or above */

/* Sad, one limit per reason */
#define THIRSTY_BELOW         25   /* moisture */
#define SOGGY_ABOVE           80   /* moisture */
#define HOT_ABOVE             33   /* temperature */
#define COLD_BELOW            12   /* temperature */
#define DARK_BELOW            15   /* light; no upper limit for light */

/* Happy bands; outside them (but not Sad) the plant is Okay. Light has
 * no upper edge: any light from HAPPY_LIGHT_LOW up is Happy. */
#define HAPPY_MOISTURE_LOW    40
#define HAPPY_MOISTURE_HIGH   70
#define HAPPY_LIGHT_LOW       30
#define HAPPY_TEMP_LOW        16
#define HAPPY_TEMP_HIGH       30

/* ---- Comparisons with hysteresis ----
 * "sticky" is true while the plant is already in the state this check leads
 * to. The limit then moves MOOD_HYSTERESIS towards the good side, so the
 * reading has to move further before the plant counts as better. */

static bool below(float value, float limit, bool sticky)
{
    float edge = sticky ? limit + MOOD_HYSTERESIS : limit;
    return value < edge;
}

static bool above(float value, float limit, bool sticky)
{
    float edge = sticky ? limit - MOOD_HYSTERESIS : limit;
    return value > edge;
}

static bool at_or_above(float value, float limit, bool sticky)
{
    float edge = sticky ? limit - MOOD_HYSTERESIS : limit;
    return value >= edge;
}

/* ---- The rules, one function per mood ---- */

static bool is_dead(const reading_t *r, bool sticky)
{
    return below(r->moisture_pct, DEAD_MOISTURE_BELOW, sticky)
        || below(r->temp_c, DEAD_TEMP_BELOW, sticky)
        || at_or_above(r->temp_c, DEAD_TEMP_FROM, sticky);
}

/* Returns the most urgent Sad reason, or REASON_NONE if the plant isn't Sad.
 * current is the reason the plant is Sad for now (REASON_NONE if it isn't). */
static reason_t sad_reason(const reading_t *r, reason_t current)
{
    if (below(r->moisture_pct, THIRSTY_BELOW, current == REASON_THIRSTY)) {
        return REASON_THIRSTY;
    }
    if (above(r->moisture_pct, SOGGY_ABOVE, current == REASON_SOGGY)) {
        return REASON_SOGGY;
    }
    if (above(r->temp_c, HOT_ABOVE, current == REASON_HOT)) {
        return REASON_HOT;
    }
    if (below(r->temp_c, COLD_BELOW, current == REASON_COLD)) {
        return REASON_COLD;
    }
    if (below(r->light_pct, DARK_BELOW, current == REASON_DARK)) {
        return REASON_DARK;
    }
    return REASON_NONE;
}

static bool is_okay(const reading_t *r, bool sticky)
{
    return below(r->moisture_pct, HAPPY_MOISTURE_LOW, sticky)
        || above(r->moisture_pct, HAPPY_MOISTURE_HIGH, sticky)
        || below(r->light_pct, HAPPY_LIGHT_LOW, sticky)
        || below(r->temp_c, HAPPY_TEMP_LOW, sticky)
        || above(r->temp_c, HAPPY_TEMP_HIGH, sticky);
}

/* Checks the rules in order; the first match wins (PB1). */
static mood_t work_out_mood(const mood_state_t *s, const reading_t *r, reason_t *reason)
{
    *reason = REASON_NONE;

    if (is_dead(r, s->mood == MOOD_DEAD)) {
        return MOOD_DEAD;
    }

    *reason = sad_reason(r, s->reason);
    if (*reason != REASON_NONE) {
        return MOOD_SAD;
    }

    if (is_okay(r, s->mood == MOOD_OKAY)) {
        return MOOD_OKAY;
    }
    return MOOD_HAPPY;
}

void mood_init(mood_state_t *s)
{
    s->mood = MOOD_HAPPY;
    s->reason = REASON_NONE;
}

mood_t mood_update(mood_state_t *s, const reading_t *r, reason_t *reason)
{
    s->mood = work_out_mood(s, r, reason);
    s->reason = *reason;
    return s->mood;
}