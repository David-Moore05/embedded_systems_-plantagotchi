# Plantagotchi – Wiring and Calibrating the Sensors

Owner: Emer · Status: **guess values in use, not measured yet**

How to wire the soil moisture, light and temperature sensors, and how to measure the calibration values: the raw ADC reading (0–4095) at each end of the moisture and light ranges. Until they are measured, `firmware/components/drivers/sensors.c` uses guesses.

The pins here are the planned ones. Once [07-wiring.md](07-wiring.md) gives the real pins, it wins.

## Soil moisture: the two-prong probe

The probe is a resistor whose value changes with how wet the soil is: very high when dry, lower when wet. The ESP32 can't measure resistance, so the probe is paired with a fixed resistor to make a **voltage divider**, which turns the resistance into a voltage the ADC can read.

**You need:** the two-prong probe (its two pins have no polarity), one **10 kΩ resistor** (brown, black, orange), and 3 or 4 jumper wires.

```
3V3 ──── probe pin 1
         probe pin 2 ──┬──── GPIO 36 (A0)
                       │
                     10 kΩ
                       │
GND ───────────────────┘
```

**Wiring, with the USB unplugged:**

1. Put the 10 kΩ resistor across two separate breadboard rows: row A and row B.
2. Connect **row B to GND**.
3. Connect **row A to GPIO 36**. On the FireBeetle it is usually labelled **A0** (sometimes VP or SVP). Check the label on your board.
4. Connect **probe pin 2 to row A**, the same row as GPIO 36.
5. Connect **probe pin 1 to 3V3**.

**What to expect:** dry soil or air pulls GPIO 36 down near 0 V, giving a **low** raw value. Water pulls it up towards 3.3 V, giving a **high** raw value. The code works whichever way round the values are.

**If dry and wet read almost the same,** change the resistor:
- if wet only reaches a low value, try a bigger resistor, e.g. 47 kΩ
- if even fairly dry soil reads near the top, try a smaller one, e.g. 4.7 kΩ

## Light: the LDR

The LDR (light-dependent resistor) works the same way: its resistance falls as the light gets brighter. Wire it exactly like the probe:

```
3V3 ──── LDR leg 1
         LDR leg 2 ──┬──── GPIO 39 (A1)
                     │
                   10 kΩ
                     │
GND ─────────────────┘
```

GPIO 39 is usually labelled **A1**. Covered, it reads **low**. Under a lamp, it reads **high**.

## Temperature: the LM35 (no calibration)

| LM35 pin (flat side facing you, legs down) | Connect to |
| --- | --- |
| Left: **+Vs** | **5V** (the LM35 needs 4–30 V, so this is the one part that uses 5 V) |
| Middle: **Vout** | **GPIO 34** (usually labelled **A2**) |
| Right: **GND** | **GND** |

Only Vout connects to an ESP32 pin. It gives 10 mV per °C, about 0.2 V at room temperature, which is safe. Check it reads close to the room temperature.

## Reading the raw values

`sensors.c` prints each reading's raw values as a **debug** log line, which is hidden normally.

1. `idf.py menuconfig` → **Component config → Log → Default log verbosity → Debug**, then save.
2. Make sure something calls `sensors_read()` (see below).
3. Flash and watch only the sensor lines:
   ```sh
   idf.py -p /dev/cu.usbserial-110 flash
   idf.py -p /dev/cu.usbserial-110 monitor --print-filter "sensors:D *:N"
   ```
   Each line looks like: `D (…) sensors: raw moisture 812, light 2030, temp 214 mV`.
4. When you're done, set the log verbosity back to **Info**. The debug line is printed from `ctrl`, which must not log in normal use.

**Until `ctrl` is written, nothing calls `sensors_read()`.** For now, add this temporary test to the top of `app_main` in `main/main.c`. **Don't commit it.**

```c
#include "sensors.h"            /* with the other includes */

/* at the start of app_main(): */
sensors_pins_t pins = { 36, 39, 34 };   /* moisture, light, temperature */
ESP_ERROR_CHECK(sensors_init(&pins));
for (;;) {
    reading_t r;
    sensors_read(&r);
    vTaskDelay(pdMS_TO_TICKS(500));
}
```

It also needs `drivers` added to `PRIV_REQUIRES` in `main/CMakeLists.txt`. Undo both changes afterwards with `git checkout -- main/main.c main/CMakeLists.txt`.

## Measuring

For each value, hold the sensor still for a few seconds and note the number the readings settle around.

| Value | How |
| --- | --- |
| `MOISTURE_ADC_DRY` | Probe in air, prongs dry |
| `MOISTURE_ADC_WET` | Prongs in a cup of water, up to the line |
| `LIGHT_ADC_DARK` | LDR covered with a finger or a cup |
| `LIGHT_ADC_BRIGHT` | LDR right under a phone torch or a desk lamp |

Then put each one in two places:
1. the `#define` of the same name in `firmware/components/drivers/sensors.c`
2. the calibration table in [07-wiring.md](07-wiring.md)

Afterwards, check the percentages make sense. Dry soil in the pot should read well under 30 %, so the waterer turns on, and freshly watered soil should read above 45 %.
