/*
 * rgb_led.h – The RGB LED, driven by LEDC PWM (IO4).
 *
 * Happy green, Okay amber, Sad red, Dead off.
 */
#pragma once

#include "esp_err.h"
#include "plant_types.h"

esp_err_t rgb_led_init(int red_gpio, int green_gpio, int blue_gpio);

/* Sets the LED to the colour for mood. */
void rgb_led_set_mood(mood_t mood);
