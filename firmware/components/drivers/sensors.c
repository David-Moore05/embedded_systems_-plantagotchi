/*
 * sensors.c – Reads soil moisture, light and temperature on ADC1 (IO1, IO2).
 *
 * Used only by ctrl, once every control cycle. Each sensor is read SAMPLES
 * times and averaged, to smooth out ADC noise. Moisture and light become
 * 0–100 % using the calibration values below. The LM35 is read in millivolts
 * (using ESP-IDF's ADC calibration) and turned into °C.
 *
 * Calibrating: the values below are guesses until measured. The wiring and
 * the steps are in docs/11-calibration.md. In short: set the log verbosity
 * to Debug, and each reading prints its raw values; note them dry and wet,
 * dark and bright, and put them below and in docs/07-wiring.md. Then set
 * the verbosity back to Info: the debug line is printed from ctrl, which
 * must not log in normal use. At Info it isn't even compiled in.
 */
#include "esp_adc/adc_oneshot.h"
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"
#include "esp_log.h"
#include "sensors.h"
#include "sensor_math.h"

#define TAG "sensors"

#define SAMPLES  8   /* ADC reads averaged per sensor, per reading */

/* Calibration: raw ADC values (0–4095). Guesses until measured, for each
 * sensor wired as a divider with 10 kΩ to GND (docs/11-calibration.md). */
#define MOISTURE_ADC_DRY   100    /* in air: 0 % */
#define MOISTURE_ADC_WET   3000   /* in water: 100 % */
#define LIGHT_ADC_DARK     100    /* covered: 0 % */
#define LIGHT_ADC_BRIGHT   3500   /* under a lamp: 100 % */

/* 12 dB reads up to about 3.1 V, the full range of the moisture and light
 * sensors. 0 dB reads up to about 950 mV, which is 0–95 °C from the LM35 at
 * 10 mV per °C, with the finest steps. */
#define SENSOR_ATTEN  ADC_ATTEN_DB_12
#define LM35_ATTEN    ADC_ATTEN_DB_0

#define DEFAULT_VREF_MV  1100   /* used only if the chip has no ADC calibration in eFuse */

static adc_oneshot_unit_handle_t adc;
static adc_cali_handle_t lm35_cali;   /* turns the LM35's raw value into mV */
static adc_channel_t moisture_ch;
static adc_channel_t light_ch;
static adc_channel_t temp_ch;

/* Finds a GPIO's ADC channel and sets it up. Fails if the GPIO isn't on
 * ADC1, since ADC2 stops working while Wi-Fi is on (C3). */
static esp_err_t setup_channel(int gpio, adc_atten_t atten, adc_channel_t *ch)
{
    adc_unit_t unit;
    esp_err_t err = adc_oneshot_io_to_channel(gpio, &unit, ch);
    if (err != ESP_OK) return err;
    if (unit != ADC_UNIT_1) return ESP_ERR_INVALID_ARG;

    adc_oneshot_chan_cfg_t cfg = { .atten = atten, .bitwidth = ADC_BITWIDTH_DEFAULT };
    return adc_oneshot_config_channel(adc, *ch, &cfg);
}

esp_err_t sensors_init(const sensors_pins_t *pins)
{
    adc_oneshot_unit_init_cfg_t unit_cfg = { .unit_id = ADC_UNIT_1 };
    esp_err_t err = adc_oneshot_new_unit(&unit_cfg, &adc);
    if (err == ESP_OK) err = setup_channel(pins->moisture_gpio, SENSOR_ATTEN, &moisture_ch);
    if (err == ESP_OK) err = setup_channel(pins->light_gpio, SENSOR_ATTEN, &light_ch);
    if (err == ESP_OK) err = setup_channel(pins->temp_gpio, LM35_ATTEN, &temp_ch);
    if (err != ESP_OK) return err;

    adc_cali_line_fitting_config_t cali_cfg = {
        .unit_id = ADC_UNIT_1,
        .atten = LM35_ATTEN,
        .bitwidth = ADC_BITWIDTH_DEFAULT,
        .default_vref = DEFAULT_VREF_MV,
    };
    return adc_cali_create_scheme_line_fitting(&cali_cfg, &lm35_cali);
}

/* Reads one channel SAMPLES times and gives the average. */
static esp_err_t read_average(adc_channel_t ch, int *out)
{
    int samples[SAMPLES];
    for (int i = 0; i < SAMPLES; i++) {
        esp_err_t err = adc_oneshot_read(adc, ch, &samples[i]);
        if (err != ESP_OK) return err;
    }
    *out = sensor_math_average(samples, SAMPLES);
    return ESP_OK;
}

/* On an error, *out is left as it was, and ctrl counts the error. */
esp_err_t sensors_read(reading_t *out)
{
    int moisture_raw, light_raw, temp_raw, temp_mv;
    esp_err_t err = read_average(moisture_ch, &moisture_raw);
    if (err == ESP_OK) err = read_average(light_ch, &light_raw);
    if (err == ESP_OK) err = read_average(temp_ch, &temp_raw);
    if (err == ESP_OK) err = adc_cali_raw_to_voltage(lm35_cali, temp_raw, &temp_mv);
    if (err != ESP_OK) return err;

    ESP_LOGD(TAG, "raw moisture %d, light %d, temp %d mV", moisture_raw, light_raw, temp_mv);
    out->moisture_pct = sensor_math_pct(moisture_raw, MOISTURE_ADC_DRY, MOISTURE_ADC_WET);
    out->light_pct = sensor_math_pct(light_raw, LIGHT_ADC_DARK, LIGHT_ADC_BRIGHT);
    out->temp_c = sensor_math_lm35_c(temp_mv);
    return ESP_OK;
}
