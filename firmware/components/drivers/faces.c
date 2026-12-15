/*
 * faces.c – The plant's face for each mood, drawn as custom LCD glyphs (IO3).
 *
 * A face is 3 columns × 2 rows of characters in columns 0–2. Its 6 glyphs
 * are loaded into the LCD's glyph slots 0–5 every time the face changes,
 * since the LCD only holds 8 custom glyphs at once. Each glyph is 5 pixels
 * wide and 8 tall: one byte per pixel row, using its low 5 bits.
 *
 * Called only by the display task (and by the bring-up test app).
 */
#include "faces.h"
#include "lcd.h"

#define FACE_COLS        3
#define FACE_ROWS        2
#define FACE_GLYPHS      (FACE_COLS * FACE_ROWS)
#define FACE_FIRST_SLOT  0
#define MOOD_COUNT       (MOOD_DEAD + 1)

/* A blank cell, for the gap between the eyes */
#define BLANK { 0, 0, 0, 0, 0, 0, 0, 0 }

/* Glyphs in reading order: top-left, top-middle, top-right, then the
 * bottom row the same way. */
static const uint8_t FACES[MOOD_COUNT][FACE_GLYPHS][LCD_GLYPH_ROWS] = {
    /* Happy: curved ^ ^ eyes, a wide smile */
    [MOOD_HAPPY] = {
        { 0b00000, 0b00000, 0b00000, 0b00100, 0b01010, 0b10001, 0b00000, 0b00000 },
        BLANK,
        { 0b00000, 0b00000, 0b00000, 0b00100, 0b01010, 0b10001, 0b00000, 0b00000 },
        { 0b00000, 0b01000, 0b00100, 0b00011, 0b00000, 0b00000, 0b00000, 0b00000 },
        { 0b00000, 0b00000, 0b00000, 0b11111, 0b00000, 0b00000, 0b00000, 0b00000 },
        { 0b00000, 0b00010, 0b00100, 0b11000, 0b00000, 0b00000, 0b00000, 0b00000 },
    },
    /* Okay: square dot eyes, a flat mouth */
    [MOOD_OKAY] = {
        { 0b00000, 0b00000, 0b00000, 0b00110, 0b00110, 0b00000, 0b00000, 0b00000 },
        BLANK,
        { 0b00000, 0b00000, 0b00000, 0b01100, 0b01100, 0b00000, 0b00000, 0b00000 },
        { 0b00000, 0b00000, 0b00000, 0b00111, 0b00000, 0b00000, 0b00000, 0b00000 },
        { 0b00000, 0b00000, 0b00000, 0b11111, 0b00000, 0b00000, 0b00000, 0b00000 },
        { 0b00000, 0b00000, 0b00000, 0b11100, 0b00000, 0b00000, 0b00000, 0b00000 },
    },
    /* Sad: dot eyes, a tear under the right one, a frown */
    [MOOD_SAD] = {
        { 0b00000, 0b00000, 0b00110, 0b00110, 0b00000, 0b00000, 0b00000, 0b00000 },
        BLANK,
        { 0b00000, 0b00000, 0b01100, 0b01100, 0b00000, 0b01000, 0b11100, 0b01000 },
        { 0b00000, 0b00011, 0b00100, 0b01000, 0b00000, 0b00000, 0b00000, 0b00000 },
        { 0b00000, 0b11111, 0b00000, 0b00000, 0b00000, 0b00000, 0b00000, 0b00000 },
        { 0b00000, 0b11000, 0b00100, 0b00010, 0b00000, 0b00000, 0b00000, 0b00000 },
    },
    /* Dead: X X eyes, a flat mouth with the tongue out */
    [MOOD_DEAD] = {
        { 0b00000, 0b10001, 0b01010, 0b00100, 0b01010, 0b10001, 0b00000, 0b00000 },
        BLANK,
        { 0b00000, 0b10001, 0b01010, 0b00100, 0b01010, 0b10001, 0b00000, 0b00000 },
        { 0b00000, 0b00000, 0b00111, 0b00000, 0b00000, 0b00000, 0b00000, 0b00000 },
        { 0b00000, 0b00000, 0b11111, 0b01110, 0b01110, 0b00100, 0b00000, 0b00000 },
        { 0b00000, 0b00000, 0b11100, 0b00000, 0b00000, 0b00000, 0b00000, 0b00000 },
    },
};

void faces_draw(mood_t mood)
{
    if (mood >= MOOD_COUNT) {
        return;
    }
    for (int i = 0; i < FACE_GLYPHS; i++) {
        uint8_t slot = FACE_FIRST_SLOT + i;
        lcd_set_glyph(slot, FACES[mood][i]);
        lcd_put_glyph(i / FACE_COLS, i % FACE_COLS, slot);
    }
}
