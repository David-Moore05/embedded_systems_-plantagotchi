/*
 * faces.h – Draws the plant's face on the LCD (IO3).
 *
 * Each mood's face is 3 columns × 2 rows of custom glyphs, in columns 0–2.
 */
#pragma once

#include "plant_types.h"

/* Draws the face for mood. */
void faces_draw(mood_t mood);
