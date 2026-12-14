# Plantagotchi – Who Writes What

The work is split by feature, so each person owns one part end to end. People connect only through headers and queues, so everyone can work in parallel against stubs.

Everything below is in the order to work on it. Update the Status column as you go: Not started, In progress, Blocked (say on what) or Done. Update it before opening the PR, so it's in the same PR as the work.

## Emer – the skeleton and everything the host sees

| Area | Files | Status |
| --- | --- | --- |
| Project docs | `docs/`, `CLAUDE.md` | Done |
| Project setup | `firmware/`, `main/main.c`, `main/config.h` | Blocked on pins from `07-wiring.md` |
| Shared types | `components/logic/plant_types.h`, `components/logic/settings.h` | Done |
| Every module's header | all other `*.h` | Done |
| Queues and message types | `main/app_queues.c/.h`, `main/app_msgs.h` | Done |
| Task skeletons (empty loops) | `main/tasks/` | Done |
| Wi-Fi and MQTT (started from L16) | `components/net/` | Done |
| Protocol | `components/protocol/` | Done |
| Settings | `components/logic/settings*` | Done |
| `cmd` task | `main/tasks/cmd_task.c` | Done |
| `mqtt_pub` task | `main/tasks/mqtt_pub_task.c` | Done |
| Host script | `host/` | Done |
| `stats` task | `main/tasks/stats_task.c` | Done |

## Holly – the hardware and what the plant shows

| Area | Files | Status |
| --- | --- | --- |
| Wiring the circuit, and the wiring doc | `docs/07-wiring.md` | In progress: pins done; breadboard rows and calibration values to add |
| Sensors and calibration | `components/drivers/sensors*` | In progress: driver written; calibration values are TODO |
| Pump LED | `components/drivers/pump*` | In progress: written, to test on the board |
| RGB LED | `components/drivers/rgb_led*` | Dropped: the RGB LED was removed from the hardware (IO4) |
| LCD driver | `components/drivers/lcd*` | In progress: written (4-bit parallel), to test on the board |
| Speaker | `components/drivers/speaker*` | In progress: written, to test on the board |
| Hardware bring-up test app | `firmware/test/bringup/` | In progress: builds, to run on the board |
| Faces | `components/drivers/faces*` | Not started |
| `display` task | `main/tasks/display_task.c` | Not started |

## David – the control loop and the case

| Area | Files | Status |
| --- | --- | --- |
| Waterer logic | `components/logic/waterer*` | Done |
| Mood rules | `components/logic/mood*` | Not started |
| Tick ISR | `components/drivers/tick*` | Not started |
| `ctrl` task, against stub sensors and pump | `main/tasks/ctrl_task.c` | Not started |
| `ctrl` task on the real hardware | `main/tasks/ctrl_task.c` | Not started |
| 3D-printed case: print files and CAD source | `case/` | In progress |
