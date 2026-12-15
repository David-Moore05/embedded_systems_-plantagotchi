/*
 * bringup.c – Hardware bring-up: checks each part with the real drivers.
 *
 * On boot it sets up every driver, prints a menu on the serial monitor and
 * waits. Each key starts one test; tests can run side by side, and 0 stops
 * them all. Nothing here waits on the hardware, so a part that isn't
 * connected just shows nothing (or prints an error) instead of hanging.
 *
 * Pins come from the firmware's main/config.h, so this app and the firmware
 * always agree with docs/07-wiring.md.
 */
#include <stdbool.h>
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/uart.h"
#include "esp_timer.h"
#include "esp_log.h"
#include "config.h"
#include "faces.h"
#include "lcd.h"
#include "pump.h"
#include "sensors.h"
#include "speaker.h"

static const char *TAG = "bringup";

#define LOOP_MS             10    /* how often keys are checked and tests stepped */
#define CONSOLE_UART        UART_NUM_0
#define UART_RX_BUF_BYTES   256   /* the driver's minimum is above the FIFO size */
#define US_PER_MS           1000
#define MS_PER_S            1000

#define KEY_ALL_OFF   '0'
#define KEY_LCD       '1'
#define KEY_PUMP      '2'
#define KEY_SPEAKER   '3'
#define KEY_SENSORS   '4'
#define KEY_FACES     '5'

#define LCD_TITLE           "I'm Plantagotchi"  /* exactly 16 chars: one full row */
#define LCD_COUNTER_FMT     "Count %lu"
#define LCD_COUNTER_MS      1000
#define PUMP_HALF_PERIOD_MS 500   /* on 0.5 s, off 0.5 s: 1 Hz */
#define SENSORS_PERIOD_MS   500
#define NOTE_GAP_MS         50    /* silence between notes, so they sound separate */
#define FACE_PERIOD_MS      2000  /* how long each face stays up */
#define FACE_TEXT_COL       4     /* text starts right of the face, as in display_task */

/* One note of the speaker test. A freq_hz of 0 is a rest. */
typedef struct {
    uint32_t freq_hz;
    uint32_t ms;
} note_t;

/* A 440 Hz beep for 0.5 s, a pause, then a C major scale from C4 to C5. */
static const note_t SPEAKER_TUNE[] = {
    { 440, 500 }, { 0, 300 },
    { 262, 300 }, { 294, 300 }, { 330, 300 }, { 349, 300 },
    { 392, 300 }, { 440, 300 }, { 494, 300 }, { 523, 600 },
};
#define SPEAKER_TUNE_LEN  (sizeof(SPEAKER_TUNE) / sizeof(SPEAKER_TUNE[0]))

/* One screen of the faces test: a mood with made-up text and readings, laid
 * out the way display_task draws them. */
typedef struct {
    mood_t mood;
    const char *mood_text;
    const char *readings_text;
} face_demo_t;

static const face_demo_t FACE_DEMOS[] = {
    { MOOD_HAPPY, "HAPPY",        "M52 L70 T21C" },
    { MOOD_OKAY,  "OKAY",         "M33 L45 T19C" },
    { MOOD_SAD,   "SAD: THIRSTY", "M18 L60 T22C" },
    { MOOD_DEAD,  "DEAD",         "M04 L12 T35C" },
};
#define FACE_DEMOS_LEN  (sizeof(FACE_DEMOS) / sizeof(FACE_DEMOS[0]))

/* Which drivers started, so a test whose driver failed is never run. */
static bool s_lcd_ok, s_pump_ok, s_sensors_ok, s_speaker_ok, s_keys_ok;

/* The state of each test. A test runs while its *_on flag is set; its
 * next_ms is when it next has something to do. */
static bool s_lcd_on, s_pump_on, s_speaker_on, s_sensors_on, s_faces_on;
static int64_t s_lcd_next_ms, s_pump_next_ms, s_speaker_next_ms, s_sensors_next_ms, s_faces_next_ms;
static uint32_t s_lcd_count;
static bool s_pump_lit;
static size_t s_note;
static size_t s_face;

static int64_t now_ms(void)
{
    return esp_timer_get_time() / US_PER_MS;
}

static void print_menu(void)
{
    printf("\n=== Plantagotchi bring-up ===\n"
           "  %c  LCD: \"%s\" on row 0, a counter on row 1\n"
           "  %c  Pump LED: blink at 1 Hz\n"
           "  %c  Speaker: 440 Hz beep, then a C major scale\n"
           "  %c  Sensors: raw, mV and value every %d ms\n"
           "  %c  Faces: each mood's face, %d s each, round and round\n"
           "  %c  Everything off\n"
           "Any other key shows this menu again.\n\n",
           KEY_LCD, LCD_TITLE, KEY_PUMP, KEY_SPEAKER, KEY_SENSORS, SENSORS_PERIOD_MS,
           KEY_FACES, FACE_PERIOD_MS / MS_PER_S, KEY_ALL_OFF);
}

/* Logs a driver's init result and returns whether it worked. */
static bool init_ok(const char *part, esp_err_t err)
{
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "%s init failed: %s. Its test is disabled.", part, esp_err_to_name(err));
        return false;
    }
    ESP_LOGI(TAG, "%s ready", part);
    return true;
}

static void init_drivers(void)
{
    const lcd_pins_t lcd_pins = {
        .rs = LCD_RS_GPIO, .e = LCD_E_GPIO,
        .d4 = LCD_D4_GPIO, .d5 = LCD_D5_GPIO, .d6 = LCD_D6_GPIO, .d7 = LCD_D7_GPIO,
    };
    const sensors_pins_t sensor_pins = {
        .moisture_gpio = MOISTURE_GPIO, .light_gpio = LIGHT_GPIO, .temp_gpio = TEMP_GPIO,
    };
    s_lcd_ok = init_ok("LCD", lcd_init(&lcd_pins));
    s_pump_ok = init_ok("Pump LED", pump_init(PUMP_LED_GPIO));
    s_speaker_ok = init_ok("Speaker", speaker_init(SPEAKER_GPIO));
    s_sensors_ok = init_ok("Sensors", sensors_init(&sensor_pins));
    s_keys_ok = init_ok("Serial keys",
                        uart_driver_install(CONSOLE_UART, UART_RX_BUF_BYTES, 0, 0, NULL, 0));
}

/* ---- Starting and stopping tests ---- */

static void all_off(void)
{
    s_lcd_on = s_pump_on = s_speaker_on = s_sensors_on = s_faces_on = false;
    lcd_clear();
    pump_set(false);
    speaker_off();
    printf("Everything off.\n");
}

/* Starts a test if its driver is ready. Returns whether it started. */
static bool start(const char *name, bool driver_ok, bool *on, int64_t *next_ms)
{
    if (!driver_ok) {
        printf("%s isn't available: its driver failed to start (see the log above).\n", name);
        return false;
    }
    *on = true;
    *next_ms = now_ms();
    printf("%s test started. Press %c to stop.\n", name, KEY_ALL_OFF);
    return true;
}

static void handle_key(int key)
{
    switch (key) {
    case KEY_ALL_OFF:
        all_off();
        break;
    case KEY_LCD:
        if (start("LCD", s_lcd_ok, &s_lcd_on, &s_lcd_next_ms)) {
            s_faces_on = false;  /* both tests use the whole screen */
            s_lcd_count = 0;
            lcd_clear();
            lcd_write_at(0, 0, LCD_TITLE);
        }
        break;
    case KEY_PUMP:
        start("Pump LED", s_pump_ok, &s_pump_on, &s_pump_next_ms);
        s_pump_lit = false;
        break;
    case KEY_SPEAKER:
        start("Speaker", s_speaker_ok, &s_speaker_on, &s_speaker_next_ms);
        s_note = 0;
        break;
    case KEY_SENSORS:
        start("Sensors", s_sensors_ok, &s_sensors_on, &s_sensors_next_ms);
        break;
    case KEY_FACES:
        if (start("Faces", s_lcd_ok, &s_faces_on, &s_faces_next_ms)) {
            s_lcd_on = false;  /* both tests use the whole screen */
            s_face = 0;
            lcd_clear();
        }
        break;
    case '\r':
    case '\n':
        break;
    default:
        print_menu();
        break;
    }
}

/* ---- One step of each test, called every loop while it runs ---- */

static void step_lcd(int64_t now)
{
    char line[LCD_COLS + 1];
    snprintf(line, sizeof(line), LCD_COUNTER_FMT, (unsigned long)s_lcd_count++);
    lcd_write_at(1, 0, line);
    s_lcd_next_ms = now + LCD_COUNTER_MS;
}

static void step_pump(int64_t now)
{
    s_pump_lit = !s_pump_lit;
    pump_set(s_pump_lit);
    s_pump_next_ms = now + PUMP_HALF_PERIOD_MS;
}

static void step_speaker(int64_t now)
{
    if (s_note >= SPEAKER_TUNE_LEN) {
        s_speaker_on = false;
        printf("Speaker test done.\n");
        return;
    }
    const note_t *note = &SPEAKER_TUNE[s_note++];
    if (note->freq_hz != 0) {
        esp_err_t err = speaker_tone(note->freq_hz, note->ms);
        if (err != ESP_OK) {
            printf("speaker_tone(%lu Hz) failed: %s\n",
                   (unsigned long)note->freq_hz, esp_err_to_name(err));
        }
    }
    s_speaker_next_ms = now + note->ms + NOTE_GAP_MS;
}

static void step_sensors(int64_t now)
{
    sensors_raw_t raw;
    reading_t reading;
    s_sensors_next_ms = now + SENSORS_PERIOD_MS;
    esp_err_t err = sensors_read_raw(&raw);
    if (err == ESP_OK) {
        err = sensors_read(&reading);
    }
    if (err != ESP_OK) {
        printf("Sensor read failed: %s\n", esp_err_to_name(err));
        return;
    }
    printf("moisture %4d raw %4d mV %3u %% | light %4d raw %4d mV %3u %% | "
           "temp %4d raw %4d mV %5.1f C\n",
           raw.moisture.raw, raw.moisture.mv, reading.moisture_pct,
           raw.light.raw, raw.light.mv, reading.light_pct,
           raw.temp.raw, raw.temp.mv, reading.temp_c);
}

static void step_faces(int64_t now)
{
    const face_demo_t *demo = &FACE_DEMOS[s_face];
    char line[LCD_COLS + 1];

    faces_draw(demo->mood);
    snprintf(line, sizeof(line), "%-*s", LCD_COLS - FACE_TEXT_COL, demo->mood_text);
    lcd_write_at(0, FACE_TEXT_COL, line);
    snprintf(line, sizeof(line), "%-*s", LCD_COLS - FACE_TEXT_COL, demo->readings_text);
    lcd_write_at(1, FACE_TEXT_COL, line);
    printf("Face: %s\n", demo->mood_text);

    s_face = (s_face + 1) % FACE_DEMOS_LEN;
    s_faces_next_ms = now + FACE_PERIOD_MS;
}

/* Runs step if the test is on and its time has come. */
static void run_if_due(bool on, int64_t next_ms, int64_t now, void (*step)(int64_t))
{
    if (on && now >= next_ms) {
        step(now);
    }
}

void app_main(void)
{
    init_drivers();
    print_menu();

    while (true) {
        uint8_t key;
        if (s_keys_ok && uart_read_bytes(CONSOLE_UART, &key, 1, 0) == 1) {
            handle_key(key);
        }
        int64_t now = now_ms();
        run_if_due(s_lcd_on, s_lcd_next_ms, now, step_lcd);
        run_if_due(s_pump_on, s_pump_next_ms, now, step_pump);
        run_if_due(s_speaker_on, s_speaker_next_ms, now, step_speaker);
        run_if_due(s_sensors_on, s_sensors_next_ms, now, step_sensors);
        run_if_due(s_faces_on, s_faces_next_ms, now, step_faces);
        vTaskDelay(pdMS_TO_TICKS(LOOP_MS));
    }
}
