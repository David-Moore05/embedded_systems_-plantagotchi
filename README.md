# embedded_systems_-plantagotchi

Hello from Hoplite 👋

 end-of-block embedded software project for CS4447. The project is worth 40% of the embedded systems subject, which is itself worth 40% of CS4447, so the project counts for 16% of the overall module mark. In summary, design and build a real-time embedded system of our own choosing. We have decided on a plant monitor called Plantagotchi

<img width="1532" height="765" alt="image" src="https://github.com/user-attachments/assets/53d33dda-2352-40d1-9f47-abb2fece7a73" />

The 7 mandatory requirements

1. At least 3 tasks at clearly different priorities
You need at least three cooks, each with a different urgency level, and you must be able to say why you ranked them that way. For example:

High: the real-time control job, like reading a sensor and switching an output.
Medium: handling commands.
Low: sending data to the laptop.

In the interview, "why is this one higher?" will be asked.

2. At least one ISR (interrupt service routine), kept short
An interrupt is a doorbell. When someone presses a button, the hardware rings the bell and the CPU drops everything to answer it.

Doing it right: you open the door, take the parcel, leave it on the table for a cook, and go back. That's the ISR passing a message to a task with a queue, semaphore or task notification.
Doing it wrong: you stand at the door and unpack the whole parcel while the kitchen is on hold.

The "FromISR APIs" are the special versions of the FreeRTOS functions that are safe to call from inside the doorbell handler, such as xQueueSendFromISR.

3. Tasks talk using queues, including one two-way exchange
A queue is the order rail in a kitchen. One cook clips a ticket on and another takes it off, so nobody shouts across the room or grabs someone else's pan. "Bi-directional" means tickets travel both ways: commands go in (e.g. "start") and status or data comes back out (e.g. "temperature is 22°C").

4. Real-time control that never breaks
This is the heart of the project. The device has to keep sensing and controlling on schedule whatever else is happening. Think of a pacemaker: it can't skip a beat because the Bluetooth is busy. If your laptop connection lags or a low-priority task gets swamped, the control loop must not notice.

5. At least one sensor or actuator

A sensor is an input, like a thermometer, light sensor or button.
An actuator is an output, like an LED, buzzer or motor.

Even an LED counts. The connection types the spec lists (GPIO, I2C, SPI, ADC) are just different kinds of wiring from the component to the board. The Arduino kits have parts you can use.

6. Talk to a laptop or phone using your own simple protocol
The device reports to a host over USB serial, Bluetooth or WiFi. The host must show data and send commands, such as start, stop or "change the target temperature to 25". The "protocol" is the agreed format for messages. A simple JSON line like {"temp": 22.5} is enough.

The important part: if you unplug the laptop, the device carries on. When you plug it back in, it picks up again.
Analogy: a shop that keeps running when the manager's phone is off.

7. Prove your timing
Saying "it's fast enough" isn't enough. You have to show evidence. Some ways to do it:

Toggle a pin: set a GPIO pin high when a task starts and low when it ends, then look at it on an oscilloscope or logic analyser. It works like a stopwatch made of electricity.
Log timings: record in code how long each task takes.
Stress test: deliberately overload the low-priority task and show the high-priority deadlines are still met. That's like proving the steak still gets flipped on time during a dish-washing pile-up.
