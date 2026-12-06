#!/usr/bin/env python3
"""Provision the Wi-Fi and MQTT settings of the gearbox test rig over USB.

The script reads the settings from ~/.config/dfr-rig/rig.env (or from the
environment), sends the serial commands `wifi` and `mqtt`, resets the rig,
and shows the network state. Refer to RIG_GUIDE.md, "Network".

rig.env has one KEY=value on each line:

    RIG_WIFI_SSID=...
    RIG_WIFI_PASS=...
    RIG_MQTT_URI=mqtt://192.168.1.3:1883
    RIG_MQTT_USER=rig
    RIG_MQTT_PASS=...

A value that starts with op:// is a 1Password reference. The script reads
it with `op read`. The script never prints a password.

Run it with the Python of PlatformIO, which has pyserial:

    ~/.platformio/penv/bin/python tools/rig_provision.py [--port PORT]
    ~/.platformio/penv/bin/python tools/rig_provision.py --show
"""
import argparse
import glob
import os
import subprocess
import sys
import time

import serial

ENV_FILE = os.path.expanduser("~/.config/dfr-rig/rig.env")
KEYS = ["RIG_WIFI_SSID", "RIG_WIFI_PASS", "RIG_MQTT_URI", "RIG_MQTT_USER", "RIG_MQTT_PASS"]


def load_settings():
    vals = {}
    if os.path.exists(ENV_FILE):
        with open(ENV_FILE) as f:
            for line in f:
                line = line.strip()
                if not line or line.startswith("#") or "=" not in line:
                    continue
                k, v = line.split("=", 1)
                vals[k.strip()] = v.strip()
    for k in KEYS:
        if k in os.environ:
            vals[k] = os.environ[k]
    for k, v in vals.items():
        if v.startswith("op://"):
            vals[k] = subprocess.run(["op", "read", v], check=True, capture_output=True,
                                     text=True).stdout.rstrip("\n")
    missing = [k for k in KEYS if k not in vals]
    if missing:
        sys.exit(f"missing in {ENV_FILE}: {', '.join(missing)}")
    for k, v in vals.items():
        if '"' in v:
            sys.exit(f"{k}: a value cannot contain a double quote")
    return vals


def find_port(port):
    if port:
        return port
    ports = glob.glob("/dev/cu.usbmodem*")
    if len(ports) != 1:
        sys.exit(f"give --port: found {ports or 'no port'}")
    return ports[0]


def read_until(ser, marks, timeout):
    """Read lines until a line contains one of the marks. Returns that line."""
    end = time.time() + timeout
    while time.time() < end:
        line = ser.readline().decode(errors="replace").rstrip()
        if not line:
            continue
        print("  " + line)
        for m in marks:
            if m in line:
                return line
    return None


def send(ser, line, marks, timeout=3.0, shown=None):
    print("> " + (shown or line))
    ser.reset_input_buffer()
    ser.write((line + "\n").encode())
    return read_until(ser, marks, timeout)


def reset(ser):
    """Reset the XIAO through the USB-Serial-JTAG: RTS pulse, DTR high (no
    download mode)."""
    ser.dtr = False
    ser.rts = True
    time.sleep(0.1)
    ser.rts = False


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[1])
    ap.add_argument("--port")
    ap.add_argument("--show", action="store_true", help="only reset the rig and show the network state")
    ap.add_argument("--wait", type=float, default=20.0, help="seconds to wait for MQTT after the reset")
    args = ap.parse_args()

    port = find_port(args.port)
    ser = serial.Serial(port, 115200, timeout=0.5)

    if not args.show:
        s = load_settings()
        ok = send(ser, f'wifi "{s["RIG_WIFI_SSID"]}" "{s["RIG_WIFI_PASS"]}"',
                  ["rig: wifi"], shown=f'wifi "{s["RIG_WIFI_SSID"]}" "********"')
        if not ok or "saved" not in ok:
            sys.exit("the rig did not save the wifi settings")
        ok = send(ser, f'mqtt {s["RIG_MQTT_URI"]} "{s["RIG_MQTT_USER"]}" "{s["RIG_MQTT_PASS"]}"',
                  ["rig: mqtt"], shown=f'mqtt {s["RIG_MQTT_URI"]} "{s["RIG_MQTT_USER"]}" "********"')
        if not ok or "saved" not in ok:
            sys.exit("the rig did not save the mqtt settings")

    print("reset the rig")
    reset(ser)
    ser.close()
    time.sleep(1.5)                       # the USB port goes away for a short time
    for _ in range(20):
        try:
            ser = serial.Serial(port, 115200, timeout=0.5)
            break
        except serial.SerialException:
            time.sleep(0.5)
    else:
        sys.exit("the port did not come back")
    # The boot log goes out before the port opens again. Ask with `net`
    # until MQTT is up.
    end = time.time() + args.wait
    state = None
    while time.time() < end:
        state = send(ser, "net", ["rig: net:"])
        if state and "mqtt up" in state:
            break
        time.sleep(2)
    ser.close()
    if not state or "mqtt up" not in state:
        sys.exit("MQTT did not connect in time. Examine the lines above.")
    print("the rig is on MQTT")


if __name__ == "__main__":
    main()
