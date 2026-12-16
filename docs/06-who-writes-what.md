# Plantagotchi – Who Writes What

The work is split by feature, so each person owns one part end to end. People connect only through headers and queues, so everyone can work in parallel against stubs.

Everything below is in the order to work on it. Update the Status column as you go: Not started, In progress, Blocked (say on what) or Done. Update it before opening the PR, so it's in the same PR as the work.

## Emer – the skeleton and everything the host sees

| Area | Files | Status |
| --- | --- | --- |
| Project docs | `docs/`, `CLAUDE.md` | Done |
| Project setup | `firmware/`, `main/main.c`, `main/config.h` | In progress: the real drivers are started; needs a board test |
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
| Wiring the circuit, and the wiring doc | `docs/07-wiring.md` | Done |
| Sensors and calibration | `components/drivers/sensors*` | Done |
| Pump LED | `components/drivers/pump*` | Done |
| Speaker | `components/drivers/speaker*` | In progress: driver written; the speaker isn't on the board yet (add-on) |
| LCD driver | `components/drivers/lcd*` | Done |
| Hardware bring-up test app | `firmware/test/bringup/` | Done |
| Faces | `components/drivers/faces*` | In progress: written, to check on the screen (bring-up key 5) |
| `display` task | `main/tasks/display_task.c` | In progress: face, mood and readings done; sound and redraw timing to do |

## David – the control loop and the case

| Area | Files | Status |
| --- | --- | --- |
| Waterer logic | `components/logic/waterer*` | Done |
| Mood rules | `components/logic/mood*` | Done |
| Tick ISR | `components/drivers/tick*` | Done but not tested (waiting for ctrl task to be done) |
| `ctrl` task, against stub sensors and pump | `main/tasks/ctrl_task.c` | Done |
| `ctrl` task on the real hardware | `main/tasks/ctrl_task.c` | Done (needs to be tested) |
| 3D-printed case: print files and CAD source | `case/` | In progress |
