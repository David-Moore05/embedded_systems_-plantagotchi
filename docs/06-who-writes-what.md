# Plantagotchi – Who Writes What

The work is split by feature, so each person owns one part end to end. People connect only through headers and queues, so everyone can work in parallel against stubs.

Everything below is in the order to work on it.

## Emer – the skeleton and everything the host sees

| Area | Files |
| --- | --- |
| Project setup: build files, `main.c`, `config.h` | `firmware/`, `main/main.c`, `main/config.h` |
| Shared types and every module's header | `components/logic/plant_types.h`, all `*.h` |
| Queues and message types | `main/app_queues.c/.h`, `main/app_msgs.h` |
| Task skeletons: each task created with its priority, core and stack, with an empty loop | `main/tasks/` |
| Wi-Fi and MQTT (started from L16) | `components/net/` |
| Protocol | `components/protocol/` |
| Settings | `components/logic/settings*` |
| `cmd` task | `main/tasks/cmd_task.c` |
| `mqtt_pub` task | `main/tasks/mqtt_pub_task.c` |
| Host script | `host/` |
| `stats` task | `main/tasks/stats_task.c` |

## Holly – the hardware and what the plant shows

| Area | Files |
| --- | --- |
| Wiring the circuit, and the wiring doc | `docs/07-wiring.md` |
| Sensors and calibration | `components/drivers/sensors*` |
| Pump LED | `components/drivers/pump*` |
| RGB LED | `components/drivers/rgb_led*` |
| LCD driver | `components/drivers/lcd*` |
| Faces | `components/drivers/faces*` |
| `display` task | `main/tasks/display_task.c` |

## David – the control loop and the case

| Area | Files |
| --- | --- |
| Waterer logic | `components/logic/waterer*` |
| Mood rules | `components/logic/mood*` |
| Tick ISR | `components/drivers/tick*` |
| `ctrl` task, against stub sensors and pump | `main/tasks/ctrl_task.c` |
| `ctrl` task on the real hardware | `main/tasks/ctrl_task.c` |
| 3D-printed case: print files and CAD source | `case/` |
