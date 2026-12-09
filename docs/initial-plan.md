# Plantagotchi – Project Plan

CS4447 Embedded Real-Time Systems · Dec 8, 2026 · @Emer O’Connor

## Overview

The Plantagotchi is a plant pot companion that reads soil moisture, light and temperature, and shows how the plant feels as a face on a 16x2 character LCD, with the three readings underneath. An RGB LED module matches the mood, and a 3D-printed case holds it all. Readings go to a host over MQTT, and the host can send commands back.

| Mood | Face and text | RGB LED |
| --- | --- | --- |
| Happy | Smiling face, `HAPPY` | Green |
| Okay | Neutral face, `OKAY` | Amber |
| Sad | Sad face, `SAD: <reason>` (e.g. THIRSTY) | Red |
| Dead | Crossed-out eyes, `DEAD` | Off |

The bottom line always shows `M<moisture %> L<light %> T<temp>C`, e.g. `M52 L70 T21C`.

**Goals**

- Meet all 7 mandatory requirements, with real-time control that keeps working whatever else the system is doing.
- Score well on innovation (25% of the mark) through the Tamagotchi personality.
- Stretch: an automatic-waterer demo, where a blue LED shows water flowing when the soil is too dry. This is the closed-loop control element.
- Stretch: real-time tasks on core 1, Wi-Fi and MQTT on core 0.

## Requirements coverage

Every mandatory requirement has a planned answer; requirement 4 depends on the auto-waterer, so we treat it as core work rather than a stretch.

| # | Requirement | How the Plantagotchi meets it |
| --- | --- | --- |
| 1 | 3+ prioritised tasks | Five tasks with rate-monotonic priorities: control, display, command, MQTT publish, stats (see Software architecture) |
| 2 | ISR deferring to a task | Timer ISR wakes the control task every 100 ms; button ISR wakes the display task. Both use `FromISR` notifications |
| 3 | Queues, incl. bi-directional | Telemetry queue (control to MQTT) and command queue (MQTT to command task), with replies on the reply topic |
| 4 | Real-time control | Auto-waterer: bang-bang control with hysteresis and a safety timeout, every 100 ms, in the highest-priority task |
| 5 | Sensor or actuator | Soil moisture and light on the ADC, an LM35 temperature sensor, an I2C LCD, an RGB LED module and the blue waterer LED |
| 6 | External interface | MQTT to the course broker: telemetry out, commands in, Grafana dashboard plus a small host script |
| 7 | Timing evidence | Task timing logged in code (period, execution time, worst case), deadline-miss counters, and an overload test showing control is unaffected |

A display that only *shows* the plant's state is monitoring, not control. The waterer is what makes requirement 4 hard to argue with, so it should be built in week 1, not left until the end.

## Hardware and wiring

All analog sensors go on ADC1 pins, because ADC2 stops working while Wi-Fi is on. Pin numbers below are ESP32 GPIO numbers; check each against the FireBeetle pinout before wiring.

| Part | Purpose | Interface | Pin (GPIO) | Notes |
| --- | --- | --- | --- | --- |
| Soil moisture sensor | Moisture % | ADC1 | 36 | Calibrate dry (air) and wet (water) to 0–100% |
| Light sensor (LDR + 10 kΩ divider) | Light % | ADC1 | 39 | Calibrate dark and bright readings |
| LM35 temperature sensor (3 pins: +Vs, Vout, GND) | °C | ADC1 | 34 | Needs a 4–30 V supply, so power it from 5 V, not 3.3 V. Vout is 10 mV per °C (0.2 V at 20 °C), safe for the ADC. Use 0 dB attenuation; readings below about 10 °C are unreliable on the ESP32's ADC |
| 16x2 LCD + I2C backpack | Face and readings | I2C | SDA 21, SCL 22 | Usually a 5 V part: see the level-shifting note below |
| Digital RGB LED module V1.0 | Mood colour | LEDC PWM ×3 | R 25, G 26, B 27 | Amber = red plus a little green. Check whether it has resistors on board (most modules do) |
| Blue LED | Waterer "pump on" | GPIO | 13 | Stands in for a pump or valve |
| Push button | Poke the plant | GPIO interrupt | 4 | Internal pull-up, active low |
| 3D-printed case | Holds the board, LCD and LEDs | – | – | Designed and printed by David; leave openings for the LCD, button and sensor leads |

The LM35 temperature is simply T (°C) = Vout (mV) / 10, using the ADC's calibrated millivolt reading.

Avoid GPIO 6–11 (wired to the flash) and the strapping pins 0, 2, 5, 12 and 15 for anything connected externally.

**Blue LED resistor.** At 3.3 V and about 10 mA, R = (3.3 − V\_F) / I = (3.3 − 3.0) / 0.010 ≈ 33 Ω.

With only 0.3 V of headroom, the current and brightness vary a lot between parts. This is the blue-LED problem from Lecture 11; if it's too dim, drive it from 5 V through a transistor.

**LCD level shifting.** Most I2C LCD backpacks run at 5 V and pull SDA and SCL up to 5 V, which is above the ESP32's 3.6 V maximum. Either use a 3.3 V-compatible module, remove the backpack's pull-ups and rely on 3.3 V ones, or put a level shifter on SDA and SCL. The contrast may also be faint at 3.3 V; adjust the backpack's potentiometer.

## Software architecture

Five application tasks with rate-monotonic priorities (shorter period, higher priority), two ISRs, and four queues; the control loop owns all sensor and setpoint state, so no task shares variables through locks.

### Tasks

| Task | Priority | Core | Trigger | Job | Stack (start, then measure) |
| --- | --- | --- | --- | --- | --- |
| `ctrl` | 6 | 1 | Every 100 ms (timer ISR) | Read sensors, run the waterer, work out the mood, send telemetry every 1 s | 4096 B |
| `display` | 4 | 1 | Mood change or button poke, at most every 250 ms | Redraw the face and readings on the LCD, and set the RGB LED colour | 4096 B |
| `cmd` | 3 | 0 | Command arrives | Parse commands, pass settings to `ctrl`, reply on the reply topic | 3072 B |
| `mqtt_pub` | 2 | 0 | Telemetry in its queue | Publish JSON readings; hold a backlog while offline | 4096 B |
| `stats` | 1 | 0 | Every 10 s | Print `vTaskGetRunTimeStats()`, stack high-water marks and deadline-miss counts | 3072 B |

Wi-Fi and the MQTT client stay on core 0, so the control loop on core 1 never waits on the network. Pinning the real-time tasks to core 1 is the spec's stretch goal; justify it in the interview with the overload test.

### Interrupts

- **Control tick.** A GPTimer alarm every 100 ms. Its callback runs in ISR context (`IRAM_ATTR`) and only calls `vTaskNotifyGiveFromISR()` to wake `ctrl`. Use GPTimer rather than the default `esp_timer`, whose callbacks run in a task, not an ISR.
- **Poke button.** A falling-edge GPIO interrupt. It ignores edges within 30 ms of the last one (debounce, timestamped with `esp_timer_get_time()`), then calls `xTaskNotifyFromISR()` to wake `display`.

### Queues

| Queue | From → to | Size | Notes |
| --- | --- | --- | --- |
| `mood_mbox` | `ctrl` → `display` | 1 item | `xQueueOverwrite()`: only the latest mood matters |
| `telemetry_q` | `ctrl` → `mqtt_pub` | 64 messages | Telemetry and events, tagged by type; about a minute of backlog at 1 s; drop the oldest when full |
| `cmd_q` | MQTT event handler → `cmd` | 4 commands | Copied out of the MQTT event and queued, as in the L16 code |
| `settings_q` | `cmd` → `ctrl` | 4 settings | `ctrl` checks it without blocking at the start of every cycle |

The bi-directional exchange for requirement 3: commands travel in through `cmd_q` and `settings_q`, and readings and events travel out through `telemetry_q`, and replies on the reply topic. Every send from `ctrl` uses a timeout of 0, so a slow or disconnected host can never delay control.

&#91;embedded content: data flow · 2 ISRs, 4 tasks, 4 queues\]

Commands reach `ctrl` only through `settings_q`, and readings leave only through `telemetry_q`, so nothing on core 0 can block the control loop.

## Mood logic and display

The mood comes from fixed bands for each reading, checked in order from Dead to Happy, with 3 units of hysteresis so the face doesn't flicker at a boundary. All thresholds are starting values to tune after calibration, and each can be changed by a command.

### Mood rules (first match wins)

| Mood | Rule | Example on screen |
| --- | --- | --- |
| Dead | M < 10, or T < 5, or T ≥ 35 | `DEAD` / `M04 L12 T35C` |
| Sad | M < 25 (THIRSTY), M > 80 (SOGGY), L < 15 (DARK), L > 90 (BRIGHT), T < 12 (COLD), T > 30 (HOT) | `SAD: THIRSTY` / `M18 L60 T22C` |
| Okay | Any reading in its amber band: M 25–40 or 70–80, L 15–30, T 12–16 or 26–30 | `OKAY` / `M33 L45 T19C` |
| Happy | Everything in its good band: M 40–70, L 30–90, T 16–26 | `HAPPY` / `M52 L70 T21C` |

When several Sad reasons apply, show the most urgent: THIRSTY, then SOGGY, HOT, COLD, DARK, BRIGHT. Hysteresis means a mood only changes once a reading is 3 units past the boundary, e.g. THIRSTY starts below 25% but clears only above 28%.

### LCD layout

| Row | Columns 0–2 | Column 3 | Columns 4–15 (12 characters) |
| --- | --- | --- | --- |
| 0 | Top half of the face | blank | Mood text, e.g. `SAD: THIRSTY` |
| 1 | Bottom half of the face | blank | Readings, e.g. `M52 L70 T21C` |

- **Mood text fits 12 characters.** That is why the Sad reasons are one short word: `SAD: THIRSTY` is exactly 12.
- **Only 8 custom characters at a time.** The LCD controller (HD44780) stores 8 custom glyphs, and each face uses 6 (3 columns × 2 rows). Load the current mood's glyphs when the mood changes, then draw. The 2 spare slots hold a closed-eye frame so the face can blink every few seconds.
- **I2C writes are slow.** Each character takes several I2C bytes through the backpack, so a full redraw can take tens of milliseconds. Rewrite only the fields that changed, and keep all LCD work in `display`, never in `ctrl`. Measure one redraw and put the number in the timing evidence.
- **Poke button.** A press shows a status page for 3 s (Wi-Fi and MQTT connected or not, waterer state), then returns to the face. Useful in the demo and for debugging.

## Real-time control: the auto-waterer

The blue LED stands in for a pump: `ctrl` switches it on when the soil is too dry and off once it's wet enough, using bang-bang control with hysteresis and a safety timeout, checked every 100 ms.

### Waterer states

| State | LED | Goes to | When |
| --- | --- | --- | --- |
| Idle | Off | Watering | Moisture < 30% |
| Watering | On | Idle | Moisture ≥ 45% |
| Watering | On | Lockout | On for 5 s without reaching 45% |
| Lockout | Off | Idle | 60 s have passed |

- **Hysteresis (30% on, 45% off)** stops the LED chattering when a noisy reading sits near one threshold, like the boiler example in Lecture 12.
- **The safety timeout** means a faulty or unplugged sensor can never leave the pump running and flood the pot.
- **It starts before the plant gets sad:** watering begins at 30%, and the face only turns THIRSTY below 25%. While watering, the top line can read `DRINKING!` instead.

### Timing requirements

- The LED changes within one control period (100 ms) of the moisture crossing a threshold.
- `ctrl` finishes each cycle before the next tick. If `ulTaskNotifyTake()` returns more than 1, a tick was missed; count it as a deadline miss.
- The tick period stays at 100 ms, with jitter well under 1 ms, even while the network or a low-priority task is overloaded.

### Demo

Pull the moisture sensor out of the soil (it reads dry) and the blue LED comes on; put it in a cup of water and it goes off. Leave it in the air to show the 5 s safety timeout and the lockout.

## Host protocol

Spec requirement 6 asks for "a simple protocol your team designs", so the protocol is ours. The L16 sample only supplies the Wi-Fi and MQTT client code. We define the topics, the message formats and the commands below. Every message from the device is one JSON object, and every message carries `v` (protocol version) and `seq` (a counter per topic), so the host can spot gaps after a disconnect.

### Topics (under `cs4447/plantagotchi/`)

| Topic | Direction | QoS | Sent | Content |
| --- | --- | --- | --- | --- |
| `telemetry` | Device → host | 0 | Every 1 s (changeable with `period`) | Readings, mood and waterer state |
| `event` | Device → host | 1 | When something changes | Boot, mood change, waterer change, button poke |
| `stats` | Device → host | 0 | Every 10 s | Timing and resource figures |
| `cmd` | Host → device | 1 | On demand | A text command |
| `reply` | Device → host | 1 | Once per command | The result of that command |
| `status` | Device → host | 1, retained | On connect and disconnect | `online`, or `offline` as the last will |

### Messages

**Telemetry**: the regular readings.

```json
{"v":1,"seq":128,"t_ms":128034,"m":52,"l":70,"t":21.4,"mood":"happy","reason":"","pump":"idle","misses":0}
```

`m` and `l` are percentages, `t` is in °C, `pump` is `idle`, `watering` or `lockout`, and `misses` is the control loop's deadline-miss count.

**Event**: sent as soon as something changes, so the host doesn't have to wait for the next reading.

```json
{"v":1,"seq":7,"t_ms":130100,"type":"pump","from":"idle","to":"watering","m":29}
```

| `type` | Extra fields | When |
| --- | --- | --- |
| `boot` | `reset` (reset reason), `fw` (firmware version) | Once after start-up |
| `mood` | `from`, `to`, `reason` | The mood changes |
| `pump` | `from`, `to`, `m` | The waterer changes state, including a timeout into lockout |
| `poke` | – | The button is pressed |

**Stats**: the figures for the timing evidence and the resource summary slide.

```json
{"v":1,"seq":13,"t_ms":130000,"misses":0,"worst_period_us":100230,"worst_exec_us":850,"worst_redraw_us":21000,
 "cpu":{"ctrl":2.1,"display":4.0,"cmd":0.1,"mqtt_pub":1.2,"stats":0.3},
 "stack_free":{"ctrl":2900,"display":2600,"cmd":1900,"mqtt_pub":2400,"stats":1500},
 "heap_free":182000,"backlog":0,"dropped":0}
```

`cpu` is each task's share in % (from `vTaskGetRunTimeStats()`), `stack_free` is each task's stack high-water mark in bytes, `worst_*` are the timing figures from the Timing evidence section, `backlog` is how many messages are waiting in `telemetry_q`, and `dropped` counts messages lost because the queue was full.

**Reply**: one per command.

```json
{"v":1,"seq":4,"cmd":"set water_on 30","ok":true,"msg":"water_on 30"}
```

### Commands

Commands are short text lines, so you can type them straight into the host script.

| Command | Effect | `msg` in the reply |
| --- | --- | --- |
| `period <ms>` | Telemetry period, 500–60000 ms | `period 2000 ms` |
| `set <name> <value>` | Change a threshold, e.g. `set water_on 30` | `water_on 30` |
| `status` | Report all current settings | `water_on 30 water_off 45 …` |
| `load <percent>` | Make `stats` burn CPU, for the overload test | `load 80` |

Anything else gets `"ok":false` with `"msg":"unknown command '<text>'"`. A bad value, such as `period 5`, also gets `"ok":false` with the reason.

### Host side

- **Display:** the provided Grafana dashboard plots moisture, light and temperature from `telemetry`, and CPU and misses from `stats`.
- **Commands:** a short Python script using `paho-mqtt`. It subscribes to every device topic, prints each message, and sends each line you type as a command. This is the zipped host code the spec asks for.

### Disconnects

The L16 code already handles them: Wi-Fi reconnects with exponential backoff (0.5 s up to 30 s), and the MQTT client reconnects on its own. Telemetry and events both travel through `telemetry_q`, tagged by type, so both are held while offline and published once the link is back. `stats` is sent with `esp_mqtt_client_enqueue()` and is simply skipped while offline. `ctrl` never waits on any of it.

## Timing evidence

The interview needs proof that the 100 ms control loop holds its deadline under load, so we log task timing in code and show the overload test live.

| Evidence | How | What it should show |
| --- | --- | --- |
| Control period and execution time | `ctrl` reads `esp_timer_get_time()` at the start and end of each cycle, and keeps the worst period, worst execution time and the miss count | A steady 100 ms period, jitter well under 1 ms, 0 misses |
| LCD redraw time | `display` times each redraw the same way and keeps the worst case | How long a redraw takes, and that it never delays the control period |
| Overload test | Send `load 80`, then unplug the hotspot, then flood the `cmd` topic | `worst_period_us` stays near 100 ms; `misses` stays 0 in `stats` and telemetry |
| CPU and memory | `vTaskGetRunTimeStats()`, `uxTaskGetStackHighWaterMark()`, `idf.py size` | Figures for the resource summary slide |

**Record numbers, print them later.** Logging inside the timed code changes the timing (the observer effect from Lecture 8), so `ctrl` only stores values; `stats` prints them every 10 s.

**Response-time analysis.** Once each task's execution time C is measured, run the RTA from Lecture 8 for the task set and put the result on a slide beside the measured worst cases.

## Timeline and team split

Holly wires the hardware, Emer sets up the codebase and writes most of the code, and David designs and prints the case; everyone writes some code, and the whole team integrates from Monday 14 Dec.

&#91;embedded content: plan by day · 3 workstreams, then the whole team\]

| Person | Owns | Code |
| --- | --- | --- |
| Holly | Wiring and testing every part | Sensor reading and calibration; the Python host script |
| Emer | Codebase setup; hands out code to the others | Task skeleton, queues, `ctrl` and the waterer, MQTT |
| David | Designing and 3D-printing the case | LCD faces and the RGB LED |

The code split is a starting point for Emer to adjust. Integrating on 14 Dec leaves a day to fix what breaks before slides and rehearsal.

## Deliverables checklist

One submission per team, with a GitHub link the lecturer can access; the submission deadline is still TBD in the spec.

- [ ] Zipped embedded source code (ESP-IDF project)
- [ ] Zipped host code (the Python command script)
- [ ] GitHub repository shared with the lecturer, with `sdkconfig` in `.gitignore` (it holds the Wi-Fi password)
- [ ] Slides: task and priority design, with each priority justified
- [ ] Slides: ISR design
- [ ] Slides: protocol definition (topics, telemetry, commands)
- [ ] Slides: timing evidence (logged worst-case figures, overload test)
- [ ] Slides: one-page resource summary (each task's priority, period or trigger and stack size; flash and RAM from `idf.py size`; CPU per task from `vTaskGetRunTimeStats()`)
- [ ] Demo rehearsed in 15 minutes, and every team member able to explain any part of the code

## Risks and open questions

All the parts are in hand, so the main risks are electrical (the LCD's 5 V backpack and the LM35's 5 V supply) and the network on the day.

| Risk | Impact | Plan |
| --- | --- | --- |
| LCD is a 5 V part | Could damage the I2C pins | Check the module first; level shifter or 3.3 V pull-ups |
| LM35 powered from 3.3 V by mistake | Wrong or no temperature readings | Wire +Vs to the 5 V pin; only Vout goes to the ESP32 |
| Blue LED dim at 3.3 V | Waterer hard to see in the demo | 33 Ω resistor, or drive it through a transistor from 5 V |
| Course broker or Wi-Fi down on the day | Host interface fails in the interview | Rehearse on a phone hotspot; control keeps working regardless, which is itself worth showing |
| ESP-IDF 6 vs the v5 sample code | L16 build may fail | If the `mqtt` component is missing, add it with `idf.py add-dependency "espressif/mqtt"` |

**Open questions**

- [ ] Is the LCD backpack pulling SDA and SCL up to 5 V? Check: power the LCD from 5 V with SDA and SCL *not* connected to the ESP32, and measure SDA to GND with a multimeter. About 5 V means a level shifter is needed.
- [ ] Change `BROKER_URI` in menuconfig from the default `test.mosquitto.org` (public: anyone can read it) to the course broker from Brightspace.
