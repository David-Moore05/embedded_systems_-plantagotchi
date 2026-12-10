# Plantagotchi – Who Writes What

The work is split by feature, so each person owns one part end to end. People connect only through headers and queues, so everyone can work in parallel against stubs.

Everything below is in the order to work on it. Update the Status column as you go: Not started, In progress or Done (when its PR is merged).

## Emer – the skeleton and everything the host sees

| Area | Files | Status |
| --- | --- | --- |
| Project docs: spec explained, plan, requirements, architecture, who writes what, testing, `CLAUDE.md` | `docs/`, `CLAUDE.md` | Done |
| Project setup: build files, `main.c`, `config.h` | `firmware/`, `main/main.c`, `main/config.h` | Not started |
| Shared types and every module's header | `components/logic/plant_types.h`, all `*.h` | Not started |
| Queues and message types | `main/app_queues.c/.h`, `main/app_msgs.h` | Not started |
| Task skeletons: each task created with its priority, core and stack, with an empty loop | `main/tasks/` | Not started |
| Wi-Fi and MQTT (started from L16) | `components/net/` | Not started |
| Protocol | `components/protocol/` | Not started |
| Settings | `components/logic/settings*` | Not started |
| `cmd` task | `main/tasks/cmd_task.c` | Not started |
| `mqtt_pub` task | `main/tasks/mqtt_pub_task.c` | Not started |
| Host script | `host/` | Not started |
| `stats` task | `main/tasks/stats_task.c` | Not started |

## Holly – the hardware and what the plant shows

| Area | Files | Status |
| --- | --- | --- |
| Wiring the circuit, and the wiring doc | `docs/07-wiring.md` | Not started |
| Sensors and calibration | `components/drivers/sensors*` | Not started |
| Pump LED | `components/drivers/pump*` | Not started |
| RGB LED | `components/drivers/rgb_led*` | Not started |
| LCD driver | `components/drivers/lcd*` | Not started |
| Faces | `components/drivers/faces*` | Not started |
| `display` task | `main/tasks/display_task.c` | Not started |

## David – the control loop and the case

| Area | Files | Status |
| --- | --- | --- |
| Waterer logic | `components/logic/waterer*` | Not started |
| Mood rules | `components/logic/mood*` | Not started |
| Tick ISR | `components/drivers/tick*` | Not started |
| `ctrl` task, against stub sensors and pump | `main/tasks/ctrl_task.c` | Not started |
| `ctrl` task on the real hardware | `main/tasks/ctrl_task.c` | Not started |
| 3D-printed case: print files and CAD source | `case/` | Not started |
