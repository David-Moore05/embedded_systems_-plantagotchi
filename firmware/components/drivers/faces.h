/*
 * faces.h – Draws the plant's face on the LCD (IO3).
 *
 * Each mood's face is 3 columns × 2 rows of custom glyphs, in columns 0–2.
 * The blink frame closes the eyes.
 */
#pragma once

#include <stdbool.h>
#include "plant_types.h"

/* Draws the face for mood, with its eyes closed when blink is true. */
void faces_draw(mood_t mood, bool blink);
