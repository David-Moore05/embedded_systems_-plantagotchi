# CLAUDE.md

Plantagotchi: a plant pot companion on a FireBeetle-ESP32 (FreeRTOS, ESP-IDF 6.1, C). It reads soil moisture, light and temperature, shows the plant's mood on a 16x2 LCD and an RGB LED, runs an auto-waterer (a blue LED stands in for the pump), and talks to a host over MQTT. CS4447 team project: Emer, Holly and David.

## Docs

All project docs are in `docs/`, numbered in reading order. Read the ones your task needs before writing code.

| Doc | Read it for |
| --- | --- |
| `docs/01-CS4447 Embedded Project Spec.pdf` | The course rules and marking |
| `docs/02-spec-explained.md` | The spec's 7 mandatory requirements in plain English |
| `docs/03-initial-plan.md` | Background and reasons; the MQTT protocol details (Host protocol section) |
| `docs/04-requirements.md` | What to build: numbered requirements (RT1, W2, H5…) |
| `docs/05-architecture.md` | How the code is organised: folders, layers, tasks, queues, interfaces, conventions, who owns what |
| `docs/06-who-writes-what.md` | Who owns which code, in the order to work on it |
| `docs/07-wiring.md` | The real circuit: pins, breadboard layout, calibration values |
| `docs/08-testing.md` | How work is checked, including the agent-check prompt |
| `docs/09-design.md` | A plain-English tour of the design: tasks, queues, peripherals, and what happens when a sensor, serial link or Wi-Fi fails |
| `docs/10-next-steps.md` | What we would do with another week: a real pump, a secure MQTT link, settings kept across restarts |
| `docs/11-calibration.md` | How to wire the soil moisture, light and temperature sensors, and measure their calibration values |

## Which doc wins when they disagree

Follow the higher doc in this list:

1. **The spec** (`01`). Course rules can't be overridden.
2. **Requirements** (`04`): what the system must do.
3. **Architecture** (`05`): how the code is structured and written.
4. **Wiring** (`07`), for physical facts only: pins, addresses and calibration. It describes the real circuit, so where it gives a pin, it beats every other doc, and `main/config.h` must match it.
5. **Testing** (`08`).
6. **Plan** (`03`): background and reasons. Where it disagrees with any doc above, the plan is out of date. Its Host protocol section is the protocol reference for any detail the requirements don't cover.
7. **Spec explained** (`02`): a plain-English guide, never a source of requirements.
8. **Design overview** (`09`): a plain-English summary of `04` and `05`, never a source of requirements.
9. **Next steps** (`10`): ideas for future work, not part of what we build now.
10. **Calibration** (`11`): how to wire and measure the sensors. The measured values themselves belong in `07` and `sensors.c`.

When you find a conflict, follow the higher doc and tell the user which docs disagree. Don't silently edit the docs to make them match.

## Build and run

The firmware is in `firmware/` and the host script in `host/` (see `05-architecture.md`). It targets **ESP-IDF 6.1**, so use its current driver APIs: the I2C master driver, ADC oneshot and GPTimer. The Wi-Fi and MQTT code in `firmware/components/net/` comes from the course's L16 sample.

```sh
cd firmware
idf.py set-target esp32
idf.py menuconfig          # L16 settings → WIFI_SSID, WIFI_PASSWORD, BROKER_URI, TEAM_NAME
idf.py build flash monitor
idf.py size
```

## Rules

- **Follow the conventions in `05-architecture.md`:** layers, one owner per resource, no magic numbers or strings, a header comment at the top of every file, and code kept as simple and readable as possible.
- **Stay inside the task:** only change the files the task is about. Other people own other areas (see `06-who-writes-what.md`).
- **Never commit `sdkconfig` or anything holding secrets** (the Wi-Fi password, broker credentials).
- **Git:** work on a branch, never on `main`, and merge through a PR. Before opening the PR, update the area's status in `docs/06-who-writes-what.md` (Done, In progress, or Blocked on what), so the change lands with the work. Run the checks in `08-testing.md` before merging.
