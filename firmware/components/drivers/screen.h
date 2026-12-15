/*
 * screen.h – Lays out the plant's state on the LCD (IO3, IO6).
 *
 *   columns 0–2: the face for the mood (faces.c)
 *   row 0 from column 4: HAPPY, OKAY, DEAD, or "SAD: " and the reason
 *   row 1 from column 4: M<moisture> L<light> T<temp>C
 *
 * Only what changed since the last draw is redrawn. Called only by the
 * display task (and by the bring-up test app), so it needs no locking.
 */
#pragma once

#include "plant_types.h"

/* Draws state, redrawing only the parts that changed. */
void screen_draw(const plant_state_t *state);

/* Forgets what is on the screen, so the next screen_draw redraws it all.
 * Call it after anything else has written to or cleared the LCD. */
void screen_reset(void);
