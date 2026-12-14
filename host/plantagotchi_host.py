"""
plantagotchi_host.py – The host side of the Plantagotchi protocol (H9).

Connects to the MQTT broker, prints every message the device sends
(telemetry, event, stats, reply and status), and sends each line you type
as a command, e.g. "status" or "set water_on 25". Type "quit" or press
Ctrl+C to stop.

The topics and commands are in docs/03-initial-plan.md ("Host protocol").

    pip install -r requirements.txt
    python plantagotchi_host.py [--broker HOST] [--team NAME]
"""
import argparse
import time

import paho.mqtt.client as mqtt

DEFAULT_BROKER = "test.mosquitto.org"
DEFAULT_TEAM = "plantagotchi"
BROKER_PORT = 1883
KEEPALIVE_S = 60

DEVICE_TOPICS = ["telemetry", "event", "stats", "reply", "status"]
CMD_TOPIC = "cmd"
QOS = 1          # receive and send at least once
QUIT_WORD = "quit"
TIME_FORMAT = "%H:%M:%S"


def on_connect(client, root, flags, reason_code, properties):
    if reason_code.is_failure:
        print(f"Could not connect: {reason_code}")
        return
    print(f"Connected. Listening on {root}/...")
    for topic in DEVICE_TOPICS:
        client.subscribe(f"{root}/{topic}", QOS)


def on_message(client, root, msg):
    topic = msg.topic.removeprefix(f"{root}/")
    payload = msg.payload.decode(errors="replace")
    print(f"{time.strftime(TIME_FORMAT)}  {topic:<9}  {payload}")


def read_commands(client, root):
    """Sends each typed line as a command until quit, Ctrl+D or Ctrl+C."""
    while True:
        try:
            line = input().strip()
        except (EOFError, KeyboardInterrupt):
            return
        if line == QUIT_WORD:
            return
        if line:
            client.publish(f"{root}/{CMD_TOPIC}", line, QOS)


def main():
    parser = argparse.ArgumentParser(description="Plantagotchi host: print device messages, send commands.")
    parser.add_argument("--broker", default=DEFAULT_BROKER, help=f"MQTT broker (default {DEFAULT_BROKER})")
    parser.add_argument("--team", default=DEFAULT_TEAM, help=f"TEAM_NAME set on the device (default {DEFAULT_TEAM})")
    args = parser.parse_args()
    root = f"cs4447/{args.team}"

    client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2, userdata=root)
    client.on_connect = on_connect
    client.on_message = on_message
    client.connect(args.broker, BROKER_PORT, KEEPALIVE_S)
    client.loop_start()   # receives in the background while we wait for typing

    print(f'Type a command and press Enter, or "{QUIT_WORD}" to stop.')
    read_commands(client, root)

    client.loop_stop()
    client.disconnect()


if __name__ == "__main__":
    main()
