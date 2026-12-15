/*
 * display_task.c – Draws the face, mood and readings: core 1 (IO3, IO6).
 *
 * Woken by a new plant state on mood_mbox. The face (columns 0–2) is redrawn
 * only when the mood changes, and each text field only when its text
 * changes (IO6). Layout, from column 4:
 *   row 0: HAPPY, OKAY, DEAD, or "SAD: " and the reason
 *   row 1: M<moisture> L<light> T<temp>C
 * The only task that touches the LCD. Sound (IO7) and redraw timing (T2)
 * are still to come.
 */
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "app_queues.h"
#include "config.h"
#include "plant_types.h"
#include "tasks.h"
#include "lcd.h"
#include "faces.h"

#define TASK_NAME "display"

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

/* What is on the screen now, so only changes are redrawn (IO6). */
typedef struct {
    bool   drawn;   /* false until the first state is drawn */
    mood_t mood;
    char   mood_text[TEXT_WIDTH + 1];
    char   readings_text[TEXT_WIDTH + 1];
} screen_t;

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

/* Writes text on row from TEXT_COL if it differs from what is shown. The
 * text is padded with spaces to the full width, so a shorter word clears
 * the end of a longer one. */
static void draw_field(uint8_t row, const char *text, char shown[TEXT_WIDTH + 1])
{
    char padded[TEXT_WIDTH + 1];
    snprintf(padded, sizeof(padded), "%-*s", TEXT_WIDTH, text);
    if (strcmp(padded, shown) == 0) {
        return;
    }
    lcd_write_at(row, TEXT_COL, padded);
    strcpy(shown, padded);
}

static void draw_state(screen_t *screen, const plant_state_t *s)
{
    char text[TEXT_WIDTH + 1];

    if (!screen->drawn || s->mood != screen->mood) {
        faces_draw(s->mood);
        screen->mood = s->mood;
    }
    format_mood(s, text, sizeof(text));
    draw_field(MOOD_ROW, text, screen->mood_text);
    format_readings(&s->reading, text, sizeof(text));
    draw_field(READINGS_ROW, text, screen->readings_text);
    screen->drawn = true;
}

static void display_task(void *arg)
{
    screen_t screen = { 0 };
    plant_state_t state;

    for (;;) {
        if (xQueueReceive(mood_mbox, &state, portMAX_DELAY) == pdTRUE) {
            draw_state(&screen, &state);
        }
    }
}

void display_task_start(void)
{
    BaseType_t ok = xTaskCreatePinnedToCore(display_task, TASK_NAME, DISPLAY_TASK_STACK, NULL,
                                            DISPLAY_TASK_PRIO, NULL, DISPLAY_TASK_CORE);
    configASSERT(ok == pdPASS);
}
