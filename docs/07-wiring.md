# Plantagotchi – Wiring

Interactive board map: https://claude.ai/artifact/BWTRNW1ZsuZGfnE6dtBnFB

Owner: Holly · Status: **wired as built.** The speaker is a possible add-on and isn't on the board.

Exactly how every part is wired, so anyone on the team can rebuild the circuit or check a connection from this page alone. The GPIO numbers match `firmware/main/config.h`. If you move a wire, update both this page and `config.h`.

Board: DFRobot FireBeetle ESP32 (DFR0478), ESP-IDF 6.1.

## Pin summary

| GPIO | `config.h` name | Part | Pin on the part | Direction | Driver |
| --- | --- | --- | --- | --- | --- |
| 36 | `MOISTURE_GPIO` | DFRobot Moisture Sensor V2 | AOUT | Analog in (ADC1) | `sensors` |
| 39 | `LIGHT_GPIO` | PT5I850AC phototransistor | Emitter (see below) | Analog in (ADC1) | `sensors` |
| 34 | `TEMP_GPIO` | LM35 | Vout | Analog in (ADC1) | `sensors` |
| 16 | `LCD_RS_GPIO` | 16x2 LCD | RS (pin 4) | Out | `lcd` |
| 17 | `LCD_E_GPIO` | 16x2 LCD | E (pin 6) | Out | `lcd` |
| 18 | `LCD_D4_GPIO` | 16x2 LCD | D4 (pin 11) | Out | `lcd` |
| 19 | `LCD_D5_GPIO` | 16x2 LCD | D5 (pin 12) | Out | `lcd` |
| 21 | `LCD_D6_GPIO` | 16x2 LCD | D6 (pin 13) | Out | `lcd` |
| 22 | `LCD_D7_GPIO` | 16x2 LCD | D7 (pin 14) | Out | `lcd` |
| 13 | `PUMP_LED_GPIO` | Blue LED ("pump") | Anode, through its resistor | Out, active high | `pump` |
| 23 | `SPEAKER_GPIO` | 2N3904 | Base, through 1 kΩ | Out (LEDC PWM) | `speaker` |

All three sensors are on ADC1, because ADC2 doesn't work while Wi-Fi is on (C3). GPIO 34, 36 and 39 are input-only pins with no internal pull-ups, which is fine for analog inputs. None of the pins above is a flash or strapping pin (C5).

## Sensors

### Soil moisture: DFRobot Moisture Sensor V2 (capacitive)

| Sensor pin | Goes to |
| --- | --- |
| VCC | 3.3 V |
| GND | GND |
| AOUT | GPIO 36 |

Wetter soil reads **higher**. Read at 12 dB attenuation (0–3.1 V).

### Light: PT5I850AC phototransistor

The phototransistor and a resistor form a divider: collector to 3.3 V, emitter to GPIO 39, and a resistor from the emitter to GND. More light means more current, so the voltage on GPIO 39 goes **up** with brightness. Read at 12 dB attenuation.

| Connection | Goes to |
| --- | --- |
| Collector | 3.3 V |
| Emitter | GPIO 39, and the resistor |
| Resistor, other end | GND |

Resistor value: _TODO (Holly)_.

### Temperature: LM35

| LM35 pin | Goes to |
| --- | --- |
| +Vs | 5 V |
| Vout | GPIO 34 |
| GND | GND |

T (°C) = Vout (mV) / 10. Read at **0 dB attenuation** (about 0–0.95 V, so up to about 95 °C), which gives finer steps than 12 dB for this small signal. The LM35 is powered from 5 V, but Vout is only 10 mV per °C, so it stays far below the ESP32's 3.6 V limit (C4). Only Vout connects to the ESP32.

## LCD: 16x2 HD44780, 4-bit parallel (no I2C backpack)

| LCD pin | Name | Goes to |
| --- | --- | --- |
| 1 | VSS | GND |
| 2 | VDD | _TODO (Holly): 5 V or 3.3 V_ |
| 3 | V0 (contrast) | _TODO (Holly): potentiometer wiper_ |
| 4 | RS | GPIO 16 |
| 5 | RW | **GND** |
| 6 | E | GPIO 17 |
| 7–10 | D0–D3 | Not connected (4-bit mode) |
| 11 | D4 | GPIO 18 |
| 12 | D5 | GPIO 19 |
| 13 | D6 | GPIO 21 |
| 14 | D7 | GPIO 22 |
| 15 | A (backlight +) | _TODO (Holly)_ |
| 16 | K (backlight −) | GND |

**Why RW is tied to GND:** the LCD can only ever be written to, so it never drives the data lines. That keeps a 5 V LCD from putting 5 V on an ESP32 pin (C4). The ESP32's 3.3 V outputs are high enough for a 5 V HD44780 (its logic-high threshold is about 2.2 V). The downside is that the driver can't read the busy flag, so `lcd.c` waits a fixed time after each command instead.

## Pump stand-in: blue LED

| Connection | Goes to |
| --- | --- |
| GPIO 13 | Resistor (_TODO (Holly): value_), then the LED's anode |
| LED cathode | GND |

Active high: driving GPIO 13 high lights the LED.

## Speaker

| Connection | Goes to |
| --- | --- |
| GPIO 23 | 1 kΩ, then the 2N3904's base |
| 2N3904 emitter | GND |
| 2N3904 collector | Speaker − |
| Speaker + | 5 V |

The transistor switches the speaker's low side, so the speaker can run from 5 V while the ESP32 pin only supplies about 2.6 mA of base current. `speaker.c` drives a 50 % square wave at the note's frequency with LEDC, and holds the pin low when silent so no current flows through the speaker.

To check (Holly): the speaker's impedance. An 8 Ω speaker straight across 5 V would pull far more than the 2N3904's 200 mA rating whenever the transistor is on, so it needs a series resistor. A flyback diode across the speaker (cathode to 5 V) also protects the transistor.

## Power

| Rail | Comes from | Feeds |
| --- | --- | --- |
| 3.3 V | FireBeetle 3V3 pin | Moisture sensor, phototransistor |
| 5 V | FireBeetle VCC pin (USB 5 V) | LM35, speaker, _LCD if 5 V_ |
| GND | FireBeetle GND | Everything |

## Breadboard layout

One 30-row breadboard. Row 1 = bunny ears end, row 30 = butt.
Strips left to right: + − | a–e | f–j | + −. Left strips = 3.3 V / GND, right strips = 5 V / GND.
Holes a–e in a row are joined, f–j in a row are joined, and every hole along a strip is joined.

### Power

| What | Colour | From | To |
|---|---|---|---|
| Lead | red | FireBeetle VCC | right + strip, row 26 |
| Lead | black | FireBeetle GND | right − strip, row 26 |
| Lead | red | FireBeetle 3V3 | j25 |
| Flat wire | grey | e25 | f25 |
| Flat wire | grey | a25 | left + strip, row 24 |
| Flat wire | grey | left − strip, row 21 | a21 |
| Flat wire | grey | e21 | f21 |
| Flat wire | grey | j21 | right − strip, row 21 |

### Soil

| What | Colour | From | To |
|---|---|---|---|
| Lead | red | Soil red | left + strip, row 29 |
| Lead | black | Soil black | left − strip, row 29 |
| Lead | green | Soil green | a29 |
| Lead | green | FireBeetle IO36 | b29 |

### Light

| What | Colour | From | To |
|---|---|---|---|
| Lead | white | Light short leg | left + strip, row 2 |
| Lead | white | Light long leg | a1 |
| Lead | white | FireBeetle IO39 | d1 |
| 10 kΩ resistor | — | e1 | e4 |
| Flat wire | grey | a4 | left − strip, row 4 |

### Temperature

| What | Colour | From | To |
|---|---|---|---|
| Lead | red | LM35 left leg | right + strip, row 2 |
| Lead | white | LM35 middle leg | j1 |
| Lead | black | LM35 right leg | right − strip, row 2 |
| Lead | white | FireBeetle IO34 | f1 |

### Screen

| What | Colour | From | To |
|---|---|---|---|
| Lead | white | Screen pin 1 | right − strip, row 6 |
| Lead | red | Screen pin 2 | right + strip, row 6 |
| Lead | white | Screen pin 3 | right − strip, row 8 |
| Lead | white | Screen pin 5 | right − strip, row 9 |
| Lead | green | Screen pin 4 | i6 |
| Lead | blue | FireBeetle IO16 | f6 |
| Lead | green | Screen pin 6 | i7 |
| Lead | blue | FireBeetle IO17 | f7 |
| Lead | green | Screen pin 11 | i8 |
| Lead | blue | FireBeetle IO18 | f8 |
| Lead | green | Screen pin 12 | i9 |
| Lead | blue | FireBeetle IO19 | f9 |
| Lead | green | Screen pin 13 | i10 |
| Lead | blue | FireBeetle IO21 | f10 |
| Lead | green | Screen pin 14 | i11 |
| Lead | blue | FireBeetle IO22 | f11 |
| Lead | red | Screen pin 15 | j14 |
| Lead | white | Screen pin 16 | right − strip, row 14 |
| 220 Ω resistor | — | g14 | g17 |
| Flat wire | grey | j17 | right + strip, row 17 |

### Blue LED

| What | Colour | From | To |
|---|---|---|---|
| Lead | blue | FireBeetle IO13 | h27 |
| 220 Ω resistor | — | g27 | g30 |
| Lead | blue | LED long leg | j30 |
| Lead | blue | LED short leg | right − strip, row 30 |

### FireBeetle pins

| Pin | Goes to |
|---|---|
| VCC | Power, right + strip, row 26 |
| GND | Power, right − strip, row 26 |
| 3V3 | Power, j25 |
| IO36 | Soil, b29 |
| IO39 | Light, d1 |
| IO34 | Temperature, f1 |
| IO16 | Screen, f6 |
| IO17 | Screen, f7 |
| IO18 | Screen, f8 |
| IO19 | Screen, f9 |
| IO21 | Screen, f10 |
| IO22 | Screen, f11 |
| IO13 | Blue LED, h27 |

## Calibration

The values are named `#define`s at the top of `firmware/components/drivers/sensors.c`. Measure them with the bring-up app (`firmware/test/bringup`, key 4), which prints the raw ADC count and millivolts of each sensor every 500 ms, then put the raw counts here and in `sensors.c`.

| Value | `sensors.c` name | How to measure | Raw ADC |
| --- | --- | --- | --- |
| Moisture, dry | `MOISTURE_ADC_DRY` | Probe in dry air | 0 |
| Moisture, wet | `MOISTURE_ADC_WET` | Probe in a glass of water, up to the line | 2550 |
| Light, dark | `LIGHT_ADC_DARK` | Phototransistor covered | _TODO_ |
| Light, bright | `LIGHT_ADC_BRIGHT` | Phone torch held over it | _TODO_ |

The LM35 needs no calibration: check that the bring-up app's reading roughly matches a thermometer.
