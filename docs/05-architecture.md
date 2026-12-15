# Plantagotchi – Codebase Architecture

How the code is organised: the folders, the modules, which task owns what, and how the modules talk to each other. The behaviour itself is in [04-requirements.md](04-requirements.md) (IDs such as RT4 or H3), and the reasons behind it are in [03-initial-plan.md](03-initial-plan.md).

## Principles

1. **One owner per resource.** Each piece of hardware and each piece of state belongs to exactly one task. Nothing is shared through global variables or mutexes. Tasks talk only through queues, task notifications and one event group.
2. **Logic is separate from hardware.** Mood rules, the waterer state machine and the protocol are plain C, with no FreeRTOS or ESP-IDF calls, so they are easy to read, explain and test.
3. **`ctrl` never waits.** Everything `ctrl` sends uses a timeout of 0, and `ctrl` never logs, touches the LCD or calls the network (RT5).
4. **Simple and readable first.** Every file opens with a comment saying what it does, and every team member should be able to explain any of it.

## Repository layout

The spec asks for the embedded code and the host code as two separate zips, so they are two top-level folders.

```
plantagotchi/
├── firmware/                    ESP-IDF project (zip 1)
│   ├── CMakeLists.txt
│   ├── sdkconfig.defaults       Committed defaults (FreeRTOS run-time stats on, etc.)
│   ├── main/
│   │   ├── CMakeLists.txt
│   │   ├── Kconfig.projbuild    "L16 settings" menu from the L16 sample: WIFI_SSID, WIFI_PASSWORD, BROKER_URI, TEAM_NAME
│   │   ├── main.c               app_main: creates everything, then starts it
│   │   ├── config.h             Pins, priorities, cores, stack sizes, periods
│   │   ├── app_msgs.h           The queue-only types (out_msg_t, setting_msg_t, timing); shared ones are in plant_types.h
│   │   ├── app_queues.c/.h      Queue and event-group handles
│   │   └── tasks/
│   │       ├── tasks.h          One *_task_start() per task: creates it pinned to its core
│   │       ├── ctrl_task.c
│   │       ├── display_task.c
│   │       ├── cmd_task.c
│   │       ├── mqtt_pub_task.c
│   │       └── stats_task.c
│   ├── test/bringup/            Hardware bring-up app: tries each part on its own, prints raw sensor values (Holly)
│   └── components/
│       ├── logic/               Pure C: no FreeRTOS, no hardware
│       │   ├── plant_types.h    reading_t, mood_t, reason_t, pump_state_t, plant_state_t, telemetry_t, event_t
│       │   ├── mood.c/.h        Mood rules, Sad-reason priority, hysteresis
│       │   ├── waterer.c/.h     Idle / Watering / Lockout state machine
│       │   ├── settings.c/.h    setting_id_t, settings_t; period and waterer settings, defaults, names and valid ranges
│       │   └── test/            Unit tests (Unity), one file per module
│       ├── protocol/            Pure C: builds JSON, parses commands
│       │   ├── protocol.c/.h
│       │   └── test/            Unit tests, run on the computer with run.sh
│       ├── drivers/             Thin wrappers over ESP-IDF drivers
│       │   ├── sensors.c/.h     ADC1: moisture, light, LM35
│       │   ├── lcd.c/.h         HD44780 over its 4-bit parallel bus
│       │   ├── faces.c/.h       Glyphs for each mood
│       │   ├── speaker.c/.h     LEDC square-wave tones through a 2N3904
│       │   ├── pump.c/.h        Blue LED on GPIO 13
│       │   └── tick.c/.h        GPTimer 100 ms ISR
│       └── net/                 From the L16 sample
│           ├── idf_component.yml  espressif/mqtt (ESP-IDF 6 no longer includes it)
│           ├── wifi.c, include/wifi.h  Connect and reconnect with backoff
│           └── mqtt.c, include/mqtt.h  Client, last will, status, commands into cmd_q
├── CLAUDE.md                    Start here for AI agents: where the docs are and which one wins
├── case/                        3D-printed case: print files (.stl) and their CAD source (David)
├── host/                        Python host script (zip 2)
│   ├── plantagotchi_host.py
│   └── requirements.txt         paho-mqtt
└── docs/                        Every plan and design doc (Markdown), plus the spec PDF
    ├── 01-CS4447 Embedded Project Spec.pdf
    ├── 02-spec-explained.md     The 7 mandatory requirements in plain English
    ├── 03-initial-plan.md       Project plan
    ├── 04-requirements.md       Numbered requirements
    ├── 05-architecture.md       This file
    ├── 06-who-writes-what.md    Who owns which code, in the order to work on it
    ├── 07-wiring.md             Wiring and breadboard coordinates (Holly)
    ├── 08-testing.md            Unit tests, manual tests and agent checks
    └── test-reports/            Agent check reports
```

Any new plan, design note or requirements doc goes in `docs/`.

`sdkconfig` goes in `.gitignore` because menuconfig writes the Wi-Fi password into it (D3).

## Layers

Each layer may use only the layers below it. Each component's `CMakeLists.txt` lists its dependencies under `REQUIRES`, so a forbidden include fails the build.

| Layer | Where | May use | Example |
| --- | --- | --- | --- |
| App | `main/main.c` | Everything | Creates queues, starts tasks and the tick ISR |
| Tasks | `main/tasks/` | logic, protocol, drivers, net, FreeRTOS | `ctrl_task` reads sensors, steps the waterer, sends telemetry |
| Logic and protocol | `components/logic`, `components/protocol` | Each other and the C library only | `mood_update(&state, &reading, &reason)` |
| Drivers and net | `components/drivers`, `components/net` | ESP-IDF, and the types in `plant_types.h` | `sensors_read(&reading)` |

Drivers don't read `config.h`. `main.c` passes them their pins in their `*_init()` call, so every pin number lives in one file.

## Tasks and what they own

| Task | Prio | Core | Woken by | Owns | Sends |
| --- | --- | --- | --- | --- | --- |
| `ctrl` | 6 | 1 | `tick` ISR notification | Sensors, pump LED, waterer and mood state, working copy of settings | `mood_mbox`, `telemetry_q`, `ctrl_timing_mbox` |
| `display` | 4 | 1 | `mood_mbox` | LCD, speaker | `display_timing_mbox` |
| `cmd` | 3 | 0 | `cmd_q` | The master copy of settings | `settings_q`, replies via `net`, `load` notification to `stats` |
| `mqtt_pub` | 2 | 0 | `telemetry_q` | The offline backlog | MQTT publishes via `net` |
| `stats` | 1 | 0 | Every 10 s | The CPU-burn loop for `load` | `stats` messages via `net` |

The ISR is not a task. The `tick` ISR (in `drivers/tick.c`) only wakes `ctrl` every 100 ms; all the real work happens in the tasks.

`cmd` is the only task that changes settings. It keeps the master copy (so it can answer `status` on its own) and sends each change to `ctrl`, which applies it at the start of its next cycle.

## Data flow

```mermaid
flowchart LR
  tickISR([tick ISR]) -- notify --> ctrl
  ctrl -- mood_mbox --> display
  ctrl -- telemetry_q --> mqtt_pub
  ctrl -- ctrl_timing_mbox --> stats
  display -- display_timing_mbox --> stats
  mqttEv([MQTT event handler]) -- cmd_q --> cmd
  cmd -- settings_q --> ctrl
  cmd -- notify: load % --> stats
  cmd -- reply --> net
  mqtt_pub --> net
  stats --> net
  net[[net: Wi-Fi + MQTT]] <--> broker[(Broker)]
```

### Queues and mailboxes

All are created in `app_queues.c`. Their message types are in `app_msgs.h`.

| Name | Type | Depth | Send / receive |
| --- | --- | --- | --- |
| `mood_mbox` | `plant_state_t` (reading, mood, reason, pump state) | 1 | `xQueueOverwrite` / `xQueueReceive` |
| `telemetry_q` | `out_msg_t` (a `telemetry_t` or `event_t`, tagged by type, with `t_ms`) | 64 | Send with timeout 0; if full, drop the oldest and count it in `dropped` |
| `cmd_q` | `mqtt_cmd_t` (`char text[64]`, defined in `net/include/mqtt.h`) | 4 | MQTT handler copies the payload in, `cmd` receives |
| `settings_q` | `setting_msg_t` (`setting_id_t id; int32_t value`) | 4 | `cmd` sends, `ctrl` drains without blocking each cycle |
| `ctrl_timing_mbox` | `ctrl_timing_t` (worst period, worst exec, misses, dropped) | 1 | `xQueueOverwrite` / `xQueuePeek` |
| `display_timing_mbox` | `display_timing_t` (worst redraw) | 1 | `xQueueOverwrite` / `xQueuePeek` |

The timing mailboxes let `stats` read `ctrl`'s figures without a shared variable, and without `ctrl` ever logging (the observer effect). `ctrl` also counts `dropped` there, since it is the task that drops the oldest message when `telemetry_q` is full. `stats` gets `backlog` from `uxQueueMessagesWaiting(telemetry_q)`.

### Event group

`net_events` has the bits `WIFI_UP` and `MQTT_UP`, set and cleared by `net`. `mqtt_pub` waits on `MQTT_UP` before sending its backlog.

## Module interfaces

These are the main public functions. Anything not listed in a header is `static`.

```c
/* logic/mood.h */
void        mood_init(mood_state_t *s);
mood_t      mood_update(mood_state_t *s, const reading_t *r, reason_t *reason);

/* logic/waterer.h */
void         waterer_init(waterer_t *w);
pump_state_t waterer_step(waterer_t *w, uint8_t moisture, int64_t now_us, const settings_t *cfg);
bool         waterer_pump_on(const waterer_t *w);

/* logic/settings.h */
void        settings_defaults(settings_t *s);
bool        settings_find(const char *name, setting_id_t *id);
const char *settings_name(setting_id_t id);
bool        settings_set(settings_t *s, setting_id_t id, int32_t value, char *err, size_t err_len);

/* protocol/protocol.h: each returns the JSON length, or -1 if buf is too small */
int  proto_telemetry(char *buf, size_t len, uint32_t seq, uint32_t t_ms, const telemetry_t *t);
int  proto_event(char *buf, size_t len, uint32_t seq, uint32_t t_ms, const event_t *e);
int  proto_stats(char *buf, size_t len, uint32_t seq, uint32_t t_ms, const stats_t *s);
int  proto_reply(char *buf, size_t len, uint32_t seq, const char *cmd, bool ok, const char *msg);
const char *proto_task_name(task_id_t id); /* the name stats reports a task under; must match the name it is created with */
bool proto_parse_cmd(const char *text, parsed_cmd_t *out);

/* drivers */
esp_err_t sensors_init(const sensors_pins_t *pins);
esp_err_t sensors_read(reading_t *out);
esp_err_t sensors_read_raw(sensors_raw_t *out);   /* raw counts and mV, for calibration */
esp_err_t lcd_init(const lcd_pins_t *pins);
void      lcd_clear(void);
void      lcd_write_at(uint8_t row, uint8_t col, const char *text);
void      lcd_set_glyph(uint8_t slot, const uint8_t rows[LCD_GLYPH_ROWS]);
void      lcd_put_glyph(uint8_t row, uint8_t col, uint8_t slot);
void      faces_draw(mood_t mood);
esp_err_t speaker_init(int gpio);
esp_err_t speaker_tone(uint32_t freq_hz, uint32_t duration_ms); /* returns at once */
void      speaker_off(void);
esp_err_t pump_init(int gpio);
void      pump_set(bool on);
esp_err_t tick_init(uint32_t period_ms, TaskHandle_t notify);

/* net */
void wifi_start(EventGroupHandle_t net_events);                     /* sets WIFI_UP */
void mqtt_start(EventGroupHandle_t net_events, QueueHandle_t cmd_q); /* sets MQTT_UP; call after wifi_start */
bool mqtt_publish(const char *topic, const char *payload, int qos, bool retain); /* false if MQTT is down; core-0 tasks only */
```

JSON is built with `snprintf` into fixed buffers. The messages have a fixed shape, so no JSON library or heap allocation is needed.

## Start-up order (`app_main`)

1. Initialise NVS (Wi-Fi needs it).
2. Create the queues, mailboxes and event group.
3. Initialise the drivers: sensors, LCD, speaker (silent), pump (off).
4. Create the tasks, pinned to their cores.
5. Start `net`. Control doesn't depend on it.
6. Start the `tick` timer **last**, so `ctrl` gets no tick before everything it uses exists.

Init failures stop the program with `ESP_ERROR_CHECK`. Once running, errors are counted and reported in `stats`, never fatal, so a sensor fault can't stop the control loop. The waterer's safety timeout covers a sensor that fails dry.

## Conventions

### Simple, concise, readable

The code should be as simple and short as it can be while still being clear. Every team member has to explain any part of it in the interview.

- Choose the plainest way that works. Avoid clever tricks, macros that hide logic, and layers nobody needs yet.
- Keep functions short, with one job each. If a function needs a comment to explain its steps, split it into well-named smaller functions.
- Use names that say what something is: `moisture_pct`, not `m` or `val`.
- Return early instead of nesting `if`s deeply.
- Delete dead code and commented-out code. Git keeps the history.
- After each major piece of work, add a unit test file in the component's `test/` folder (see [08-testing.md](08-testing.md)).

### No magic numbers or strings

Every literal number or string with a meaning gets a name, defined in one place:

| What | Where | Example |
| --- | --- | --- |
| Pins, priorities, cores, stack sizes, periods, queue depths | `main/config.h` | `#define CTRL_PERIOD_MS 100` |
| Settings (period and waterer), their names, defaults and valid ranges | `logic/settings.c` (one table) | `{ "water_on", 30, 0, 100 }` |
| MQTT topics and their QoS, protocol version, firmware version | `protocol/protocol.h` | `#define TOPIC_TELEMETRY "telemetry"` |
| JSON keys, command words, the names sent for each enum | `protocol/protocol.c` (format strings and name tables) | `[MOOD_HAPPY] = "happy"` |
| Reply texts | `main/tasks/cmd_task.c` | `#define MSG_UNKNOWN "unknown command '%s'"` |
| Fixed numbers only one module uses, such as the mood thresholds | The top of that module's `.c` file | `#define MOOD_HYSTERESIS 3` in `logic/mood.c` |
| Mood and Sad-reason texts for the LCD | `logic/mood.c` (one table, indexed by `mood_t` / `reason_t`) | `"THIRSTY"` |
| Calibration values | `drivers/sensors.c` | `#define MOISTURE_ADC_DRY 2900` |

Only `0`, `1` and empty strings may appear as bare literals. Use `enum`s, not integers, for states and IDs (`PUMP_WATERING`, not `1`).

### File header comment

Every `.c` and `.h` file starts with a short comment that says what the file does, which task or tasks use it, and anything a reader must know before changing it:

```c
/*
 * waterer.c – Auto-waterer state machine (Idle, Watering, Lockout).
 *
 * Turns the pump on below the water_on threshold and off at water_off,
 * with a safety timeout and lockout so a failed sensor can't flood the pot.
 * Pure logic: no hardware or FreeRTOS calls. Called only by ctrl_task.
 */
```

Each public function in a header gets a one-line comment too. Inside functions, comment *why*, not *what*.

### Other rules

- **Names:** functions are prefixed with their module name (`waterer_step`, `lcd_write_at`), and types end in `_t`.
- **Logging:** use `ESP_LOGx` with one tag per file. Never log in `ctrl` or inside an ISR.
- **ISR:** mark it `IRAM_ATTR`, call only `FromISR` functions, and finish with `portYIELD_FROM_ISR`.

## Build and run

```sh
cd firmware
idf.py set-target esp32
idf.py menuconfig          # L16 settings → WIFI_SSID, WIFI_PASSWORD, BROKER_URI, TEAM_NAME
idf.py build flash monitor
idf.py size                # Flash and RAM figures for the resource slide

cd ../host
pip install -r requirements.txt
python plantagotchi_host.py
```
