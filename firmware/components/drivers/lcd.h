/*
 * lcd.h – The 16x2 HD44780 LCD, through its I2C backpack.
 *
 * Only the display task calls these (IO6). Custom glyphs are stored in the
 * LCD's 8 slots and drawn by slot number.
 */
#pragma once

#include <stdint.h>
#include "esp_err.h"
#include "driver/i2c_types.h"

#define LCD_GLYPH_SLOTS 8   /* custom characters the LCD can hold */
#define LCD_GLYPH_ROWS  8   /* pixel rows in each custom character */

esp_err_t lcd_init(i2c_port_num_t port, int sda, int scl, uint8_t addr);

/* Writes text starting at row, col. */
void lcd_write_at(uint8_t row, uint8_t col, const char *text);

/* Stores a custom glyph in slot (0–7). Each row byte uses its low 5 bits. */
void lcd_set_glyph(uint8_t slot, const uint8_t rows[LCD_GLYPH_ROWS]);

/* Draws the custom glyph in slot at row, col. */
void lcd_put_glyph(uint8_t row, uint8_t col, uint8_t slot);
