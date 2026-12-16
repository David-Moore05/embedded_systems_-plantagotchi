/*
 * lcd.h – The 16x2 HD44780 LCD, driven directly over its 4-bit parallel bus.
 *
 * There is no I2C backpack: the ESP32 drives RS, E and D4–D7 as plain GPIO
 * outputs. RW is tied to GND, so the LCD never drives the bus and the driver
 * waits a fixed time after each command instead of reading the busy flag.
 * Nothing here can hang: with no LCD connected, the writes just go nowhere.
 *
 * Only the display task calls these (IO6). Custom glyphs are stored in the
 * LCD's 8 slots and drawn by slot number.
 */
#pragma once

#include <stdint.h>
#include "esp_err.h"

#define LCD_ROWS        2
#define LCD_COLS        16
#define LCD_GLYPH_SLOTS 8   /* custom characters the LCD can hold */
#define LCD_GLYPH_ROWS  8   /* pixel rows in each custom character */

/* The GPIO wired to each LCD pin. */
typedef struct {
    int rs;
    int e;
    int d4;
    int d5;
    int d6;
    int d7;
} lcd_pins_t;

/* Sets up the pins and puts the LCD in 4-bit, 2-line mode, cleared, cursor off. */
esp_err_t lcd_init(const lcd_pins_t *pins);

/* Blanks the whole screen. */
void lcd_clear(void);

/* Writes text starting at row, col. Text past the last column is cut off. */
void lcd_write_at(uint8_t row, uint8_t col, const char *text);

/* Stores a custom glyph in slot (0–7). Each row byte uses its low 5 bits. */
void lcd_set_glyph(uint8_t slot, const uint8_t rows[LCD_GLYPH_ROWS]);

/* Draws the custom glyph in slot at row, col. */
void lcd_put_glyph(uint8_t row, uint8_t col, uint8_t slot);
