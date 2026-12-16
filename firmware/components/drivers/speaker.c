/*
 * speaker.c – Square-wave tones on the speaker with LEDC PWM (IO7).
 *
 * The LEDC timer sets the pitch and the channel's duty turns the sound on
 * (50 %) or off (0 %, pin held low). A one-shot esp_timer ends each tone, so
 * speaker_tone() never blocks. Only one task should play sounds.
 */
#include "speaker.h"
#include "driver/ledc.h"
#include "esp_timer.h"

#define SPEAKER_MODE        LEDC_LOW_SPEED_MODE
#define SPEAKER_TIMER       LEDC_TIMER_0
#define SPEAKER_CHANNEL     LEDC_CHANNEL_0
#define SPEAKER_RESOLUTION  LEDC_TIMER_10_BIT
#define SPEAKER_DUTY_ON     512   /* half of 2^10: a 50 % square wave */
#define SPEAKER_DUTY_OFF    0
#define SPEAKER_START_HZ    440   /* any valid pitch; it starts silent */
#define US_PER_MS           1000

static esp_timer_handle_t s_stop_timer;

static void set_duty(uint32_t duty)
{
    ledc_set_duty(SPEAKER_MODE, SPEAKER_CHANNEL, duty);
    ledc_update_duty(SPEAKER_MODE, SPEAKER_CHANNEL);
}

static void stop_timer_cb(void *arg)
{
    set_duty(SPEAKER_DUTY_OFF);
}

esp_err_t speaker_init(int gpio)
{
    ledc_timer_config_t timer = {
        .speed_mode = SPEAKER_MODE,
        .timer_num = SPEAKER_TIMER,
        .duty_resolution = SPEAKER_RESOLUTION,
        .freq_hz = SPEAKER_START_HZ,
        .clk_cfg = LEDC_AUTO_CLK,
    };
    esp_err_t err = ledc_timer_config(&timer);
    if (err != ESP_OK) {
        return err;
    }
    ledc_channel_config_t channel = {
        .gpio_num = gpio,
        .speed_mode = SPEAKER_MODE,
        .channel = SPEAKER_CHANNEL,
        .timer_sel = SPEAKER_TIMER,
        .duty = SPEAKER_DUTY_OFF,
    };
    err = ledc_channel_config(&channel);
    if (err != ESP_OK) {
        return err;
    }
    esp_timer_create_args_t stop_args = {
        .callback = stop_timer_cb,
        .name = "speaker_stop",
    };
    return esp_timer_create(&stop_args, &s_stop_timer);
}

esp_err_t speaker_tone(uint32_t freq_hz, uint32_t duration_ms)
{
    if (s_stop_timer == NULL) {
        return ESP_ERR_INVALID_STATE;
    }
    speaker_off();
    esp_err_t err = ledc_set_freq(SPEAKER_MODE, SPEAKER_TIMER, freq_hz);
    if (err != ESP_OK) {
        return err;
    }
    set_duty(SPEAKER_DUTY_ON);
    return esp_timer_start_once(s_stop_timer, (uint64_t)duration_ms * US_PER_MS);
}

void speaker_off(void)
{
    if (s_stop_timer == NULL) {
        return;
    }
    esp_timer_stop(s_stop_timer);  /* fails harmlessly if no tone is playing */
    set_duty(SPEAKER_DUTY_OFF);
}
