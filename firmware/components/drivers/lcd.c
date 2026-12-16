/*
 * lcd.c – HD44780 16x2 LCD over a 4-bit parallel bus (RW tied to GND).
 *
 * Each byte is sent as two nibbles on D4–D7, latched by a pulse on E. RS
 * picks command (low) or character data (high). Because RW is grounded the
 * busy flag can't be read, so every write waits the datasheet's worst-case
 * time instead. A 16-character line takes about 1 ms.
 *
 * Used only by the display task (IO6), so it needs no locking.
 */
#include <stdbool.h>
#include "lcd.h"
#include "driver/gpio.h"
#include "esp_rom_sys.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

/* HD44780 commands */
#define CMD_CLEAR          0x01
#define CMD_ENTRY_MODE     0x06  /* cursor moves right, no display shift */
#define CMD_DISPLAY_OFF    0x08
#define CMD_DISPLAY_ON     0x0C  /* display on, cursor and blink off */
#define CMD_FUNCTION_SET   0x28  /* 4-bit bus, 2 lines, 5x8 font */
#define CMD_SET_CGRAM_ADDR 0x40
#define CMD_SET_DDRAM_ADDR 0x80

/* Nibbles for the datasheet's "initialisation by instruction" sequence */
#define INIT_NIBBLE_8BIT   0x3
#define INIT_NIBBLE_4BIT   0x2
#define INIT_8BIT_REPEATS  3

#define ROW1_DDRAM_OFFSET  0x40  /* row 0 starts at 0x00, row 1 at 0x40 */
#define GLYPH_SLOT_MASK    0x07
#define NIBBLE_MASK        0x0F
#define NIBBLE_BITS        4
#define DATA_PINS          4

/* Timings from the HD44780 datasheet, with margin */
#define POWER_ON_WAIT_MS   50    /* > 40 ms after Vcc rises */
#define INIT_LONG_WAIT_US  5000  /* > 4.1 ms after the first 8-bit nibble */
#define INIT_SHORT_WAIT_US 200   /* > 100 us after the others */
#define ENABLE_PULSE_US    1     /* E high for > 450 ns */
#define COMMAND_WAIT_US    50    /* > 37 us for most commands */
#define CLEAR_WAIT_US      2000  /* > 1.52 ms for clear */

static lcd_pins_t s_pins;
static bool s_ready;

static void pulse_enable(void)
{
    gpio_set_level(s_pins.e, 1);
    esp_rom_delay_us(ENABLE_PULSE_US);
    gpio_set_level(s_pins.e, 0);
    esp_rom_delay_us(ENABLE_PULSE_US);
}

static void write_nibble(uint8_t nibble)
{
    const int data_pins[DATA_PINS] = { s_pins.d4, s_pins.d5, s_pins.d6, s_pins.d7 };
    for (int bit = 0; bit < DATA_PINS; bit++) {
        gpio_set_level(data_pins[bit], (nibble >> bit) & 1);
    }
    pulse_enable();
}

/* Sends one byte, high nibble first. is_data picks character data or a command. */
static void write_byte(uint8_t value, bool is_data)
{
    gpio_set_level(s_pins.rs, is_data);
    write_nibble(value >> NIBBLE_BITS);
    write_nibble(value & NIBBLE_MASK);
    esp_rom_delay_us(COMMAND_WAIT_US);
}

static void command(uint8_t cmd)
{
    write_byte(cmd, false);
}

static void set_cursor(uint8_t row, uint8_t col)
{
    uint8_t offset = (row == 0) ? 0 : ROW1_DDRAM_OFFSET;
    command(CMD_SET_DDRAM_ADDR | (offset + col));
}

static bool in_range(uint8_t row, uint8_t col)
{
    return s_ready && row < LCD_ROWS && col < LCD_COLS;
}

static esp_err_t setup_pins(void)
{
    const int pins[] = { s_pins.rs, s_pins.e, s_pins.d4, s_pins.d5, s_pins.d6, s_pins.d7 };
    uint64_t mask = 0;
    for (size_t i = 0; i < sizeof(pins) / sizeof(pins[0]); i++) {
        mask |= 1ULL << pins[i];
    }
    gpio_config_t cfg = {
        .pin_bit_mask = mask,
        .mode = GPIO_MODE_OUTPUT,
    };
    esp_err_t err = gpio_config(&cfg);
    for (size_t i = 0; i < sizeof(pins) / sizeof(pins[0]); i++) {
        gpio_set_level(pins[i], 0);
    }
    return err;
}

/* The LCD powers up in 8-bit mode, or in an unknown state after a reset of
 * the ESP32 alone. This sequence gets it into 4-bit mode from either. */
static void enter_4bit_mode(void)
{
    vTaskDelay(pdMS_TO_TICKS(POWER_ON_WAIT_MS));
    gpio_set_level(s_pins.rs, 0);
    for (int i = 0; i < INIT_8BIT_REPEATS; i++) {
        write_nibble(INIT_NIBBLE_8BIT);
        esp_rom_delay_us(i == 0 ? INIT_LONG_WAIT_US : INIT_SHORT_WAIT_US);
    }
    write_nibble(INIT_NIBBLE_4BIT);
    esp_rom_delay_us(INIT_SHORT_WAIT_US);
}

esp_err_t lcd_init(const lcd_pins_t *pins)
{
    s_pins = *pins;
    esp_err_t err = setup_pins();
    if (err != ESP_OK) {
        return err;
    }
    enter_4bit_mode();
    command(CMD_FUNCTION_SET);
    command(CMD_DISPLAY_OFF);
    s_ready = true;
    lcd_clear();
    command(CMD_ENTRY_MODE);
    command(CMD_DISPLAY_ON);
    return ESP_OK;
}

void lcd_clear(void)
{
    if (!s_ready) {
        return;
    }
    command(CMD_CLEAR);
    esp_rom_delay_us(CLEAR_WAIT_US);
}

void lcd_write_at(uint8_t row, uint8_t col, const char *text)
{
    if (!in_range(row, col)) {
        return;
    }
    set_cursor(row, col);
    for (; *text != '\0' && col < LCD_COLS; text++, col++) {
        write_byte((uint8_t)*text, true);
    }
}

void lcd_set_glyph(uint8_t slot, const uint8_t rows[LCD_GLYPH_ROWS])
{
    if (!s_ready || slot >= LCD_GLYPH_SLOTS) {
        return;
    }
    command(CMD_SET_CGRAM_ADDR | (slot * LCD_GLYPH_ROWS));
    for (int i = 0; i < LCD_GLYPH_ROWS; i++) {
        write_byte(rows[i], true);
    }
    /* Point the LCD back at the screen, so the next character isn't written
     * into the glyph memory. */
    set_cursor(0, 0);
}

void lcd_put_glyph(uint8_t row, uint8_t col, uint8_t slot)
{
    if (!in_range(row, col)) {
        return;
    }
    set_cursor(row, col);
    write_byte(slot & GLYPH_SLOT_MASK, true);
}
