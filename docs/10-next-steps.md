# Plantagotchi – Next Steps

What we would do with another week, and how. Each change builds on the current design rather than replacing it. The design itself is in [09-design.md](09-design.md).

## 1. Replace the blue LED with a real water pump

**Now:** a blue LED on GPIO 13 stands in for the pump. When the waterer turns the pump on, the LED lights.

**Next:** drive a small 5 V water pump that pumps from a reservoir into the pot, so the Plantagotchi really waters the plant.

**How:**
- **Hardware.** A pump draws far more current than an ESP32 pin can supply (a few hundred mA against about 20 mA), and it's a motor. So GPIO 13 switches a **logic-level MOSFET** or a relay module, and the pump runs from its own 5 V supply. A **flyback diode** across the pump protects the circuit from the voltage spike when the motor turns off. All grounds are joined.
- **Code.** Almost nothing changes. Only `ctrl` touches the pump, and only through `pump_set(on)` in `drivers/pump.c`. The waterer logic, the safety timeout, the lockout and the `pump` events all stay as they are.
- **Tuning.** The 5 s safety timeout and the 30 % / 45 % thresholds would be set from the pump's real flow rate and how quickly the soil reading responds. They are already settings, so they can be tuned live with `set water_timeout` and similar commands, without reflashing.
- **Safety.** The timeout matters more with real water. A reservoir level sensor would also stop the pump running dry.

## 2. Secure the MQTT link

**Now:** we use the public broker `test.mosquitto.org` with no password and no encryption. Anyone who knows our topic names can read the plant's data. Worse, they can **send it commands**: change the watering settings with `set`, or load the CPU with `load`.

**Next:** only our host can command the board.

**How:**
- Use a private broker, or a free hosted one, with a **username and password**, and encrypt the link with **TLS**: `mqtts://` on port 8883. ESP-IDF's MQTT client supports both. It needs the broker's certificate and the credentials set in `menuconfig`.
- The credentials stay in `sdkconfig`, which is never committed, the same as the Wi-Fi password.
- On the broker, give the board and the host their own accounts. Only the host may publish on `cmd`, and only the board may publish on the other topics.

## 3. Keep settings across a restart

**Now:** settings changed by command live only in RAM. After a power cut or reset, the board goes back to the starting values in `settings.c`. A plant tuned with `set water_on 25` would quietly forget it.

**Next:** changed settings survive a restart.

**How:**
- Save each setting to **NVS**, the ESP32's key-value storage in flash, when `cmd` changes it. `main.c` already starts NVS, because Wi-Fi needs it.
- At start-up, read the saved values over the defaults, then give them to both `cmd` (the master copy) and `ctrl` (the working copy) before the tasks start, so the two copies still agree from the first cycle.
- Check each saved value with the same range rules as a command, so a corrupt value falls back to the default instead of being trusted.
- Only `cmd` writes to flash, and only when a setting changes. That's rare, so flash wear isn't a concern, and `ctrl` never waits on flash.

## Smaller fixes

These are the known limits from [09-design.md](09-design.md), each a small change:

- **Bursts of commands:** make `cmd_q` deeper, so pasting several commands at once doesn't drop any.
- **Sensor errors:** add an error count to the `stats` message, so a failing sensor is visible from the host.
