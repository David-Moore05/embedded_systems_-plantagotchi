# Plantagotchi – Requirements

CS4447 Embedded Real-Time Systems · Sources: [the course spec](01-CS4447%20Embedded%20Project%20Spec.pdf) (draft) and [03-initial-plan.md](03-initial-plan.md)

The Plantagotchi is a plant pot companion. It reads soil moisture, light and temperature, shows the plant's mood as a face on a 16x2 LCD, plays a sound for each mood it changes to, waters the plant automatically (shown by a blue LED), and reports to a host over MQTT.

"Spec" in the tables refers to the numbered mandatory requirements in the course spec. **Must** means required to pass a spec requirement; **Should** means planned but not mandatory.

## 1. Constraints

| ID | Requirement |
| --- | --- |
| C1 | Must run on FreeRTOS with ESP-IDF on the FireBeetle-ESP32. |
| C2 | Must be written in C. |
| C3 | Analog sensors must use ADC1 pins, because ADC2 doesn't work while Wi-Fi is on. |
| C4 | No external part may drive an ESP32 pin above 3.6 V. The LCD's RW pin is tied to GND so it never drives its data lines, and only the LM35's Vout connects to the ESP32. |
| C5 | Must not use GPIO 6–11 (flash) or strapping pins 0, 2, 5, 12, 15 for external parts. |

## 2. Real-time system (spec 1, 2, 3, 4, 7)

| ID | Spec | Requirement |
| --- | --- | --- |
| RT1 | 1 | Must have at least 3 FreeRTOS tasks at different priorities, each with a stated reason. Plan: `ctrl` 6, `display` 4, `cmd` 3, `mqtt_pub` 2, `stats` 1, ranked rate-monotonically. |
| RT2 | 2 | A hardware timer ISR (GPTimer) must wake `ctrl` every 100 ms using `vTaskNotifyGiveFromISR()` and do nothing else. |
| RT3 | 3 | Tasks must pass data only through queues. There must be at least one two-way exchange: commands go in through `cmd_q` and `settings_q`, and telemetry, events and replies come out through `telemetry_q` and the `reply` topic. |
| RT4 | 4 | `ctrl` must read all sensors and run the waterer every 100 ms, and finish each cycle before the next tick. |
| RT5 | 4 | `ctrl` must never block on another task. Every send from `ctrl` uses a timeout of 0. |
| RT6 | 4 | The tick jitter must stay under 1 ms, with 0 deadline misses, under network load, during disconnects and when a low-priority task is overloaded. |
| RT7 | 7 | `ctrl` must count deadline misses (when `ulTaskNotifyTake()` returns more than 1) and record the worst-case period. `stats` prints these figures, never `ctrl`. |
| RT8 | — | Should pin real-time tasks to core 1 and Wi-Fi/MQTT to core 0 (spec stretch goal). |

## 3. Sensing and outputs (spec 5)

| ID | Requirement |
| --- | --- |
| IO1 | Must read soil moisture (capacitive sensor, ADC1, GPIO 36) and light (phototransistor, ADC1, GPIO 39) as 0–100 %, using calibrated dry/wet and dark/bright values. |
| IO2 | Must read temperature in °C from an LM35 (ADC1, GPIO 34, 5 V supply), using T = Vout (mV) / 10. |
| IO3 | Must show a mood face (6 custom glyphs) and mood text on LCD row 0, and `M<m> L<l> T<t>C` on row 1, over the LCD's 4-bit parallel bus (RS 16, E 17, D4–D7 on 18, 19, 21, 22). |
| IO4 | Dropped: the RGB LED was removed from the design. |
| IO5 | Must drive the blue "pump" LED (GPIO 13) from the waterer. |
| IO6 | All LCD writes must happen in `display`, and only changed fields are redrawn. |
| IO7 | Should play a short pre-set sound on the speaker (GPIO 23, through a 2N3904) for each mood, played whenever the mood changes to it: one sound each for Happy, Okay, Sad and Dead. `display` plays it, without waiting for it to finish. |

## 4. Plant behaviour

| ID | Requirement |
| --- | --- |
| PB1 | The mood must follow the rules below. The first match wins. |
| PB2 | Mood changes must use 3 units of hysteresis. |
| PB3 | When several Sad reasons apply, the most urgent must be shown: THIRSTY, SOGGY, HOT, COLD, DARK, BRIGHT. |
| PB4 | The mood thresholds below are fixed (named constants, not settings): starting points to tune after calibration. Only the telemetry period and the waterer's on and off thresholds, timeout and lockout can be changed by command. |

| Mood | Rule |
| --- | --- |
| Dead | M < 10, T < 5 or T ≥ 35 |
| Sad | M < 25 THIRSTY, M > 80 SOGGY, L < 15 DARK, L > 90 BRIGHT, T < 12 COLD, T > 30 HOT |
| Okay | M 25–40 or 70–80, L 15–30, T 12–16 or 26–30 |
| Happy | M 40–70, L 30–90, T 16–26 |

## 5. Auto-waterer (real-time control, spec 4)

| ID | Requirement |
| --- | --- |
| W1 | The waterer must always run automatically. It must turn on below 30 % moisture and off at 45 % or above (bang-bang control with hysteresis). |
| W2 | Watering must stop after 5 s if moisture hasn't reached 45 %, then lock out for 60 s (safety timeout). |
| W3 | The LED must change within 100 ms (one control period) of the moisture crossing a threshold. |

## 6. Host interface (spec 6)

| ID | Requirement |
| --- | --- |
| H1 | Must use our own protocol over MQTT, defined in the plan's Host protocol section. Topics live under `cs4447/plantagotchi/`: `telemetry`, `event`, `stats`, `reply` and `status` go out, and `cmd` comes in. Every outgoing message is JSON carrying `v` (version) and `seq`. |
| H2 | Must publish telemetry every second (QoS 0): `t_ms`, `m`, `l`, `t`, `mood`, `reason`, `pump`, `misses`. |
| H3 | Must publish an `event` (QoS 1) on boot, mood change and waterer change. |
| H4 | Must publish `stats` every 10 s: CPU % and free stack per task, worst period, execution and redraw times, misses, free heap, backlog and dropped count. |
| H5 | Must accept the text commands `period <ms>`, `set <name> <value>`, `status` and `load <percent>`. Each gets one JSON reply on `reply` with `ok` and `msg`. |
| H6 | Must publish a retained `online` on `status`, with `offline` as the last will. |
| H7 | Must keep up to 64 telemetry and event messages while offline (dropping the oldest when full) and publish them on reconnect. |
| H8 | Wi-Fi must reconnect with exponential backoff (0.5 s up to 30 s). Control must keep working whether the host is connected or not (see RT6). |
| H9 | A Python host script (`paho-mqtt`) must print every device message and send typed commands. Grafana shows the data. |

## 7. Timing evidence (spec 7)

| ID | Requirement |
| --- | --- |
| T1 | `ctrl` must timestamp each cycle with `esp_timer_get_time()` and keep the worst period and worst execution time. |
| T2 | `display` must time each LCD redraw and keep the worst case. |
| T3 | An overload test must show the period still at 100 ms and `misses` = 0 during `load 80`, a hotspot disconnect and a flood of commands. |
| T4 | Must report each task's CPU use (`vTaskGetRunTimeStats()`), stack high-water marks and `idf.py size`. |
| T5 | Should include response-time analysis using measured execution times, compared with the measured worst cases. |

## 8. Deliverables

| ID | Requirement |
| --- | --- |
| D1 | Zipped embedded source code and zipped host code: one submission, with a GitHub link the lecturer can access. |
| D2 | Slides covering task/priority design, ISR design, protocol, timing evidence and a one-slide resource summary. |
| D3 | `sdkconfig` must not be committed (it holds the Wi-Fi password). |
| D4 | A 15-minute demo on 17 Dec 2026. Every team member must be able to explain any part of the code. |
