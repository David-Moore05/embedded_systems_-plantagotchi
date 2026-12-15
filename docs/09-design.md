# Plantagotchi – How the Design Works

A plain-English tour of the Plantagotchi's design: the tasks, the interrupt, the queues and the peripherals, and what happens when a sensor, a serial link or Wi-Fi fails. It's written so anyone on the team can explain the whole system in the interview.

This page explains; it doesn't decide. The requirements are in [04-requirements.md](04-requirements.md) and the code structure is in [05-architecture.md](05-architecture.md). If this page disagrees with either, they win.

## The big idea

The Plantagotchi does two very different kinds of work:

- **Real-time control:** read the sensors and run the waterer every 100 ms, on time, every time.
- **Everything else:** draw the LCD, talk to the network, answer commands and report figures. This can be slow, and the network can vanish at any moment.

The design keeps these apart, so the slow, unreliable work can never delay the control loop:

1. **Two cores.** The control loop runs on **core 1**. Wi-Fi, MQTT and the network tasks run on **core 0**.
2. **Priorities.** The most urgent task has the highest priority, so it always runs first when it's ready.
3. **Queues only.** Tasks never share variables. They pass messages through queues, and the control loop never waits on any queue.
4. **One owner per peripheral.** Each piece of hardware is used by exactly one task, so no locks are needed.

## The tasks

There are five tasks of our own. Priorities are **rate-monotonic**: the shorter a task's period, the higher its priority.

| Task | Core | Priority | Wakes up | What it does |
| --- | --- | --- | --- | --- |
| `ctrl` | 1 | 6 (highest) | Every 100 ms, from the timer interrupt | Reads the three sensors, runs the waterer and switches the pump LED, works out the mood, and sends the mood, telemetry and events on |
| `display` | 1 | 4 | When `ctrl` sends a new plant state | Redraws the face and readings on the LCD, and plays the new mood's sound whenever the mood changes |
| `cmd` | 0 | 3 | When a command arrives | Carries out `period`, `set`, `status` and `load`, and replies to the host |
| `mqtt_pub` | 0 | 2 | When telemetry or an event is queued | Turns each one into JSON and publishes it, holding them back while offline |
| `stats` | 0 | 1 (lowest) | Every 10 s | Collects timing, CPU, stack and memory figures, logs them and publishes them. Also burns CPU on purpose for the overload test |

ESP-IDF adds its own tasks on core 0: the Wi-Fi driver, the network stack and the MQTT client.

**Why `ctrl` and `display` share core 1:** they are the two tasks the user sees react. `ctrl` has the higher priority, so it interrupts `display` mid-redraw whenever a tick arrives.

### The interrupt

A hardware timer (**GPTimer**) fires every 100 ms. Its interrupt handler does one thing: it wakes `ctrl` with `vTaskNotifyGiveFromISR()`. All the real work happens in the task, not in the interrupt, so the interrupt is over in microseconds.

When `ctrl` wakes, `ulTaskNotifyTake()` tells it how many ticks arrived since it last woke. Normally that's 1. If it's more, `ctrl` missed a deadline and adds 1 to `misses`. `ctrl` also times every cycle with `esp_timer_get_time()` and keeps the worst period and worst execution time. It never prints them itself, because printing would slow the loop being measured. `stats` prints them instead.

## The queues

All tasks talk through these. Every one is created at start-up in `app_queues.c`.

| Queue | From → to | Holds | Why this shape |
| --- | --- | --- | --- |
| `mood_mbox` | `ctrl` → `display` | 1 plant state | A **mailbox**: `ctrl` always overwrites it with the latest state. `display` only ever needs the latest mood, and `ctrl` never waits for it |
| `telemetry_q` | `ctrl` → `mqtt_pub` | 64 messages | Readings and events. It doubles as the **offline backlog**: about a minute of readings at 1 a second |
| `cmd_q` | MQTT client → `cmd` | 4 commands | Each command the host sends |
| `settings_q` | `cmd` → `ctrl` | 4 changes | Setting changes. `ctrl` checks it without waiting at the start of each cycle |
| `ctrl_timing_mbox` | `ctrl` → `stats` | 1 | `ctrl`'s worst period, worst execution time, `misses` and `dropped` |
| `display_timing_mbox` | `display` → `stats` | 1 | `display`'s worst redraw time |

There is also one **event group**, `net_events`, with two flags: `WIFI_UP` and `MQTT_UP`. The network code sets and clears them, and `mqtt_pub` waits on `MQTT_UP`.

**The two-way exchange.** Commands come in: host → `cmd_q` → `cmd` → `settings_q` → `ctrl`. Results go out: `ctrl` → `telemetry_q` → `mqtt_pub` → host, and `cmd` → reply → host.

```mermaid
flowchart LR
  tick([GPTimer ISR]) -- notify --> ctrl
  subgraph core1 [Core 1: real time]
    ctrl
    display
  end
  subgraph core0 [Core 0: network and reporting]
    cmd
    mqtt_pub
    stats
    net[[Wi-Fi + MQTT]]
  end
  ctrl -- mood_mbox --> display
  ctrl -- telemetry_q --> mqtt_pub
  ctrl -- ctrl_timing_mbox --> stats
  display -- display_timing_mbox --> stats
  net -- cmd_q --> cmd
  cmd -- settings_q --> ctrl
  cmd -- load % --> stats
  cmd -- reply --> net
  mqtt_pub --> net
  stats --> net
  net <--> broker[(Broker)] <--> host[Host script]
```

**`ctrl` never waits.** Every send from `ctrl` uses a timeout of 0: it either succeeds at once or `ctrl` moves on. If `telemetry_q` is full, `ctrl` throws away the oldest message to make room and counts it in `dropped`. A slow LCD, a full queue or a missing network can make data late or lost, but never make `ctrl` late.

## The peripherals

Each peripheral has exactly one owner task, so two tasks can never fight over the same hardware.

| Peripheral | What it's for | How it's driven | Owner |
| --- | --- | --- | --- |
| Capacitive soil moisture sensor | Moisture, 0–100 % (wetter reads lower) | ADC1 (one-shot reads) | `ctrl` |
| Phototransistor | Light, 0–100 % (brighter reads higher) | ADC1 | `ctrl` |
| LM35 | Temperature in °C (10 mV per °C) | ADC1 | `ctrl` |
| Blue LED | Stands in for the pump | GPIO on/off | `ctrl` |
| 16x2 LCD | Face, mood text and readings | 6 GPIO outputs: its 4-bit parallel bus | `display` |
| Speaker, through a 2N3904 | A sound for each mood it changes to | LEDC PWM square wave | `display` |
| GPTimer | The 100 ms tick | Hardware timer interrupt | Starts `ctrl`'s cycle |
| Wi-Fi radio | Link to the broker | ESP-IDF Wi-Fi driver | `net` (Wi-Fi and MQTT code) |

The sensors use **ADC1** only, because ADC2 stops working while Wi-Fi is on. The exact pins are in [07-wiring.md](07-wiring.md) and `main/config.h`.

## What happens when things fail

### A sensor fails

**At start-up:** if a sensor or any driver fails to initialise, the board stops straight away with an error, using `ESP_ERROR_CHECK`. A wiring fault shows up at boot, not hours later.

**While running:** a failed read is never fatal. `ctrl` counts the error and carries on with its 100 ms cycle. One bad sensor can't stop the control loop, the display or the network.

**The dangerous case is the moisture sensor failing "dry"**, for example by being pulled out of the soil or coming unplugged. It would read dry forever, and a naive waterer would pump forever. The waterer's **safety timeout** stops this:

1. Moisture reads below 30 %, so watering starts and the pump LED goes on.
2. After 5 s the moisture still hasn't reached 45 %, so the waterer gives up and goes into **lockout**. The pump LED goes off.
3. After 60 s of lockout, it may try again.

The pump can therefore run for at most 5 s in every 65 s, however wrong the sensor is. Each change also sends a `pump` event, so the host sees *watering → lockout* and can tell something is wrong.

**Wrong readings are visible.** Every reading goes into telemetry, and an impossible value pushes the mood to Sad or Dead. For example, a temperature far outside 5–35 °C reads as Dead. A faulty sensor shows up on the face and on the host, rather than failing silently.

> **Open:** 05 says sensor errors are "counted and reported in stats", but the stats message has no field for the count yet. The `ctrl` and `stats` owners should agree where it goes.

### A serial link fails

The board's only serial link is **the USB serial port to a computer**. It is only for flashing and for log messages. The plant doesn't need it. Unplugged, the board runs exactly the same. The only regular log line is `stats` every 10 s, and `ctrl` never logs at all, so the serial port can't slow the control loop either way.

**The LCD is not on a serial bus.** It is driven over its 4-bit parallel bus: six plain GPIO outputs. Its RW pin is tied to GND, so the ESP32 only ever writes to it and waits a fixed time after each command, instead of reading the LCD's busy flag. If the LCD is unplugged or broken, nothing can hang: the writes simply go nowhere, and the screen is blank.
- `ctrl` is unaffected either way. It never waits for `display`; it just overwrites the 1-deep mood mailbox. If `display` falls behind, it draws the latest mood when it catches up, so mood changes never queue up.
- `ctrl` has the higher priority on core 1, so a slow redraw can't take time away from the control loop.
- A slow redraw shows up in `stats` as a large `worst_redraw_us`.

### Wi-Fi fails

Everything network-related is on core 0, and nothing on core 1 waits for it, so **the plant keeps working normally offline**: it keeps reading, watering, showing its mood and timing itself.

What happens on the network side:

1. **The broker notices** the board has gone, about 45 s after it stops answering (1.5 × the 30 s keep-alive). It then publishes the board's **last will**, a retained `status offline`, so the host knows.
2. **Wi-Fi retries with exponential backoff:** about 0.5 s, 1 s, 2 s, 4 s and so on, capped at 30 s. Each wait has ±25 % random jitter, so several boards wouldn't all retry at the same moment. The board never gives up.
3. **Readings and events wait in `telemetry_q`.** `mqtt_pub` holds the message it was sending and sleeps until `MQTT_UP`. Up to 64 more pile up in the queue. If it fills, `ctrl` drops the oldest and counts it in `dropped`, so the most recent minute of data is kept.
4. **`stats` reports are skipped** while offline. They're a snapshot, and a fresh one comes 10 s later. They still appear on the serial log.
5. **Commands can't arrive,** because the host can't reach the board.
6. **On reconnect,** the MQTT client connects again by itself. The board publishes a retained `status online`, and `mqtt_pub` sends the held message and then the whole backlog, oldest first.

The host can spot data lost *between* the board and the host by a gap in a topic's `seq` numbers. Data the board had to drop itself is counted in `dropped` in `stats`.

**If only the broker or the host fails,** with Wi-Fi still up, the effect is the same: MQTT is down, so the backlog builds up and drains when the broker is back. The plant carries on.

### The board is overloaded

This isn't on the lecturer's list, but it's the other failure the design guards against. The `load <percent>` command makes `stats` burn that share of core 0 in a busy loop. `stats` has the lowest priority and is on the other core from `ctrl`, so the control period should stay at 100 ms with `misses` at 0. The overload test (T3) checks this during `load 80`, a hotspot disconnect and a flood of commands, all at once.

## Known limits

- **Bursts of commands:** `cmd_q` holds 4, and the MQTT client runs at a higher priority than `cmd`. If more than 4 commands arrive at once, the extras are dropped with a log line, and the host gets no reply for them. Typing normally is fine. With more time, we'd make `cmd_q` deeper or reply `busy` for a dropped command.
- **`load 100` burns 90 %:** every 100 ms slice leaves one tick free, so core 0's idle task runs and the watchdog stays happy.
- **Sensor error count:** not yet reported anywhere (see above).
