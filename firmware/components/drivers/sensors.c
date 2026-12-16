/*
 * sensors.c – Soil moisture, light and LM35 temperature on ADC1 (IO1, IO2).
 *
 * Uses the ESP-IDF ADC oneshot driver with line-fitting calibration to get
 * millivolts. Moisture and light are read at 12 dB attenuation (0–3.1 V);
 * the LM35 is read at 0 dB (0–0.95 V), which gives finer steps for its
 * small 10 mV/°C signal.
 *
 * The calibration values below are TODO until the parts are measured with
 * the bring-up app (firmware/test/bringup, key 4). Called only by ctrl.
 */
#include "sensors.h"
#include <math.h>
#include "esp_adc/adc_oneshot.h"
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"

/* ---- Calibration (raw ADC counts at 12 dB) ----
 * Checked on the board. Wetter and brighter both read higher. */
#define MOISTURE_ADC_DRY   0     /* measured: probe in dry air */
#define MOISTURE_ADC_WET   2550  /* measured: probe in a glass of water */
#define LIGHT_ADC_DARK     100   /* checked: cupped in the dark reads 0 % */
#define LIGHT_ADC_BRIGHT   4095  /* measured with 10 kΩ: torch saturates at 4095, bright room reads ~3500–3700 */

#define LM35_MV_PER_C      10.0f /* LM35 datasheet: 10 mV per °C */

#define PERCENT_MAX        100
#define DEFAULT_VREF_MV    1100  /* used only if the chip has no eFuse Vref */

#define WIDE_ATTEN         ADC_ATTEN_DB_12  /* moisture and light */
#define TEMP_ATTEN         ADC_ATTEN_DB_0   /* LM35 */

/* One sensor: its ADC channel and the calibration for its attenuation. */
typedef struct {
    adc_channel_t channel;
    adc_cali_handle_t cali;
} sensor_t;

static adc_oneshot_unit_handle_t s_adc;
static adc_cali_handle_t s_cali_wide;
static adc_cali_handle_t s_cali_temp;
static sensor_t s_moisture, s_light, s_temp;

static esp_err_t make_cali(adc_atten_t atten, adc_cali_handle_t *out)
{
    adc_cali_line_fitting_config_t cfg = {
        .unit_id = ADC_UNIT_1,
        .atten = atten,
        .bitwidth = ADC_BITWIDTH_DEFAULT,
        .default_vref = DEFAULT_VREF_MV,
    };
    return adc_cali_create_scheme_line_fitting(&cfg, out);
}

/* Finds gpio's ADC1 channel and sets its attenuation. */
static esp_err_t add_sensor(int gpio, adc_atten_t atten, adc_cali_handle_t cali,
                            sensor_t *out)
{
    adc_unit_t unit;
    esp_err_t err = adc_oneshot_io_to_channel(gpio, &unit, &out->channel);
    if (err != ESP_OK) {
        return err;
    }
    if (unit != ADC_UNIT_1) {
        return ESP_ERR_INVALID_ARG;  /* ADC2 doesn't work with Wi-Fi on (C3) */
    }
    out->cali = cali;
    adc_oneshot_chan_cfg_t cfg = {
        .atten = atten,
        .bitwidth = ADC_BITWIDTH_DEFAULT,
    };
    return adc_oneshot_config_channel(s_adc, out->channel, &cfg);
}

esp_err_t sensors_init(const sensors_pins_t *pins)
{
    adc_oneshot_unit_init_cfg_t unit_cfg = { .unit_id = ADC_UNIT_1 };
    esp_err_t err = adc_oneshot_new_unit(&unit_cfg, &s_adc);
    if (err == ESP_OK) err = make_cali(WIDE_ATTEN, &s_cali_wide);
    if (err == ESP_OK) err = make_cali(TEMP_ATTEN, &s_cali_temp);
    if (err == ESP_OK) err = add_sensor(pins->moisture_gpio, WIDE_ATTEN, s_cali_wide, &s_moisture);
    if (err == ESP_OK) err = add_sensor(pins->light_gpio, WIDE_ATTEN, s_cali_wide, &s_light);
    if (err == ESP_OK) err = add_sensor(pins->temp_gpio, TEMP_ATTEN, s_cali_temp, &s_temp);
    return err;
}

static esp_err_t read_sample(const sensor_t *sensor, sensor_sample_t *out)
{
    esp_err_t err = adc_oneshot_read(s_adc, sensor->channel, &out->raw);
    if (err != ESP_OK) {
        return err;
    }
    return adc_cali_raw_to_voltage(sensor->cali, out->raw, &out->mv);
}

esp_err_t sensors_read_raw(sensors_raw_t *out)
{
    if (s_adc == NULL) {
        return ESP_ERR_INVALID_STATE;
    }
    esp_err_t err = read_sample(&s_moisture, &out->moisture);
    if (err == ESP_OK) err = read_sample(&s_light, &out->light);
    if (err == ESP_OK) err = read_sample(&s_temp, &out->temp);
    return err;
}

/* Maps raw linearly from at_zero (0 %) to at_full (100 %), clamped to 0–100.
 * Works whichever of at_zero and at_full is larger. */
static uint8_t to_percent(int raw, int at_zero, int at_full)
{
    int pct = (raw - at_zero) * PERCENT_MAX / (at_full - at_zero);
    if (pct < 0) {
        return 0;
    }
    if (pct > PERCENT_MAX) {
        return PERCENT_MAX;
    }
    return (uint8_t)pct;
}

/* Maps light raw to 0–100 % on a square-root curve so normal indoor light reads
 * mid-range; measured: dim room raw ~1400 → ~58 %.
 * fraction is the same clamped 0–1 straight-line value as to_percent. */
static uint8_t light_percent(int raw)
{
    float fraction = (float)(raw - LIGHT_ADC_DARK) / (LIGHT_ADC_BRIGHT - LIGHT_ADC_DARK);
    if (fraction < 0.0f) {
        fraction = 0.0f;
    }
    if (fraction > 1.0f) {
        fraction = 1.0f;
    }
    return (uint8_t)(PERCENT_MAX * sqrtf(fraction));
}

esp_err_t sensors_read(reading_t *out)
{
    sensors_raw_t raw;
    esp_err_t err = sensors_read_raw(&raw);
    if (err != ESP_OK) {
        return err;
    }
    out->moisture_pct = to_percent(raw.moisture.raw, MOISTURE_ADC_DRY, MOISTURE_ADC_WET);
    out->light_pct = light_percent(raw.light.raw);
    out->temp_c = raw.temp.mv / LM35_MV_PER_C;
    return ESP_OK;
}
