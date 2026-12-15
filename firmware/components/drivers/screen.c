/*
 * screen.c – Lays out the face, mood and readings on the LCD (IO3, IO6).
 *
 * Remembers what it last drew. The face is redrawn only when the mood
 * changes, and each text field only when its text changes. Each field is
 * padded with spaces to its full width, so a shorter word clears the end
 * of a longer one.
 */
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include "screen.h"
#include "faces.h"
#include "lcd.h"

#define TEXT_COL       4                       /* text starts right of the face */
#define TEXT_WIDTH     (LCD_COLS - TEXT_COL)   /* 12 characters */
#define MOOD_ROW       0
#define READINGS_ROW   1
#define PCT_SHOWN_MAX  99                      /* keeps M and L to two digits */
#define SAD_PREFIX     "SAD: "
#define READINGS_FMT   "M%02u L%02u T%02dC"

static const char *const MOOD_WORDS[] = {
    [MOOD_HAPPY] = "HAPPY",
    [MOOD_OKAY]  = "OKAY",
    [MOOD_SAD]   = "SAD",
    [MOOD_DEAD]  = "DEAD",
};

static const char *const REASON_WORDS[] = {
    [REASON_NONE]    = "",
    [REASON_THIRSTY] = "THIRSTY",
    [REASON_SOGGY]   = "SOGGY",
    [REASON_HOT]     = "TOO HOT",
    [REASON_COLD]    = "COLD",
    [REASON_DARK]    = "DARK",
    [REASON_BRIGHT]  = "BRIGHT",
};

/* What is on the screen now. */
static bool s_drawn;   /* false until the first draw, and after screen_reset */
static mood_t s_mood;
static char s_mood_text[TEXT_WIDTH + 1];
static char s_readings_text[TEXT_WIDTH + 1];

static uint8_t cap_pct(uint8_t pct)
{
    return pct > PCT_SHOWN_MAX ? PCT_SHOWN_MAX : pct;
}

static void format_mood(const plant_state_t *s, char *out, size_t len)
{
    if (s->mood == MOOD_SAD && s->reason != REASON_NONE) {
        snprintf(out, len, SAD_PREFIX "%s", REASON_WORDS[s->reason]);
    } else {
        snprintf(out, len, "%s", MOOD_WORDS[s->mood]);
    }
}

static void format_readings(const reading_t *r, char *out, size_t len)
{
    snprintf(out, len, READINGS_FMT, cap_pct(r->moisture_pct), cap_pct(r->light_pct),
             (int)lroundf(r->temp_c));
}

/* Writes text on row from TEXT_COL if it differs from shown. */
static void draw_field(uint8_t row, const char *text, char shown[TEXT_WIDTH + 1])
{
    char padded[TEXT_WIDTH + 1];
    snprintf(padded, sizeof(padded), "%-*s", TEXT_WIDTH, text);
    if (s_drawn && strcmp(padded, shown) == 0) {
        return;
    }
    lcd_write_at(row, TEXT_COL, padded);
    strcpy(shown, padded);
}

void screen_draw(const plant_state_t *state)
{
    char text[TEXT_WIDTH + 1];

    if (!s_drawn || state->mood != s_mood) {
        faces_draw(state->mood);
        s_mood = state->mood;
    }
    format_mood(state, text, sizeof(text));
    draw_field(MOOD_ROW, text, s_mood_text);
    format_readings(&state->reading, text, sizeof(text));
    draw_field(READINGS_ROW, text, s_readings_text);
    s_drawn = true;
}

void screen_reset(void)
{
    s_drawn = false;
}
