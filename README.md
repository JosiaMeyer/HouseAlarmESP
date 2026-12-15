# HouseAlarmESP

Test bench and project template for a bare **ESP32 DevKit** (ESP32-WROOM-32, 4 MB
flash, no PSRAM, no PCB). It runs the standard web firmware: WiFi setup from a phone,
web pages on your own network, push alerts, file manager and online updates. A demo
input and output show the board working. A new project starts from this one and
replaces the demo with its own hardware.

**Install / update page:** `https://josiameyer.github.io/HouseAlarmESP/` (works once GitHub Pages is on;
the page itself is in [`docs/`](docs))

**Contents:** [Features](#features) · [Installing the firmware](#installing-the-firmware) ·
[Updating](#updating) · [Pin map](#pin-map) ·
[Building the firmware yourself](#building-the-firmware-yourself) ·
[Publishing a new version](#publishing-a-new-version) · [Tests](#tests)

## Features

- **HOME**: live values over a WebSocket, including the demo Test Input
  (OPEN / CLOSED) and Test Output.
- **ALARM**: Alarm Status follows GPIO 5 (closed to GND = ARMED, open = DISARMED, logged);
  TOGGLE ALARM ON/OFF gives a pulse on GPIO 19 (Switch Alarm On/Off green while it lasts).
  Camera Status (GPIO 17) and Camera On/Off (GPIO 23, TOGGLE CAMERA ON/OFF) work the same.
  Olarm On/Off (GPIO 25, TOGGLE OLARM ON/OFF) stays on or off until pressed again.
- **REPORTS**: the general event log.
- **NETWORK**: WiFi network, signal, IP address, gateway, mDNS name and MAC address.
  With **Search for devices on the network** on (SETTINGS, default off) also a table of
  the devices found, with your own text per device. Kept in `IPAddresslist.txt`.
- **OTHER**: a second row of tabs:
  - **SETTINGS**: WiFi networks (list, add, delete, networks in range), system name,
    time zone, logging, debounce, scheduled reboot, remote-access password,
    START FRESH. Tap **?** beside a setting for help.
  - **FILES**: the files on the device (view, download, upload, delete).
  - **NTFY**: free push alerts on your phone through ntfy.sh, with a test button.
  - **ABOUT**: remote access, memory, firmware **update from GitHub** (CHECK / INSTALL)
    and **GO BACK** to the version installed before an update.
- **Remote access**: visitors from outside your network (port forward) see only
  HOME. With a password (set on SETTINGS, only from home) they can LOG IN for one
  day and use everything.
- **Themes**: Light, Dark, Auto and colour looks; a drop-down on every page.
- **BOOT button** on the DevKit: hold 10 s for the WiFi setup hotspot, 30 s for a
  factory reset.

## Installing the firmware

No PlatformIO needed:

1. Open the install page in Chrome or Edge, plug the DevKit into the PC with a USB
   **data** cable, press **CONNECT**, choose **Erase**, then **Install**. (If no port
   shows up, hold **BOOT** while the install starts.)
2. The board opens the WiFi hotspot **HouseAlarmESP-Setup**. Connect a phone to it;
   the setup page opens by itself (otherwise browse to `http://192.168.4.1/`). Pick
   your network, type the password, choose **Automatic (DHCP)** or a **fixed IP**,
   press **SAVE & RESTART**.
3. Put the phone back on your normal WiFi and open `http://housealarmesp.local/`
   (or the fixed IP). With several access points / mesh WiFi, `.local` names may
   only work on the board's own access point; use the IP address then.

**More networks:** SETTINGS → **WiFi Networks** → **ADD NETWORK** (up to 8). At
start-up the board tries the saved networks in range, strongest first. If none can
be reached for about 5 minutes, the setup hotspot opens by itself for 5 minutes so
you can add one from a phone.

## Updating

ABOUT page → **CHECK FOR UPDATE** → **INSTALL FROM GITHUB**. The new firmware goes
into the spare app slot and is used only when it arrived complete and verified
(HTTPS with certificate check); settings and files are kept. Without internet at the
board, install with a USB cable from the install page. Not happy with a new version?
ABOUT → **GO BACK TO …** restarts with the previous one.

Online updates use `FW_UPDATE_URL` in `HouseAlarmESP/src/01_Main.h`, the GitHub Pages
address. The repository must be public, with Pages serving `docs/` from `main`.

## Pin map

| Part | GPIO | Notes |
|---|---|---|
| On-board LED | 2 | HIGH = on; 5 s on / 30 s off while running (each switch-on counted on the serial port), fast blink = setup hotspot |
| BOOT button | 0 | LOW = pressed; 10 s WiFi hotspot, 30 s factory reset |
| Test Input (demo) | 4 | internal pull-up; button or wire to GND = CLOSED |
| Test Output (demo) | 18 | HIGH = ON; LED + 330R to GND |
| Alarm Status | 5 | internal pull-up; contact to GND closed = ARMED, open = DISARMED (3.3 V only) |
| Switch Alarm On/Off | 19 | HIGH pulse of ALARM_TOGGLE_MS (05_ThisSystem.h, 1000 ms) per TOGGLE press |
| Camera Status | 17 | internal pull-up; contact to GND closed = ARMED, open = DISARMED (3.3 V only) |
| Camera On/Off | 23 | HIGH pulse of CAMERA_TOGGLE_MS (05_ThisSystem.h, 1000 ms) per TOGGLE press |
| Olarm On/Off | 25 | HIGH = ON; flips at each TOGGLE OLARM ON/OFF press; OFF after a restart |

Avoid GPIO 6–11 (flash); 34–39 are inputs only without pull-ups; 12 and 15 are
strapping pins.

## Building the firmware yourself

```
cd HouseAlarmESP
pio run -e usb -t upload                                   # first time, USB
pio run -e ota -t upload --upload-port <device ip>         # later, over WiFi
```

Each build writes `firmware_out/HouseAlarmESP_v<ver>.bin` (update) and
`HouseAlarmESP_v<ver>_full.bin` (new board). Your own upload targets go in
`private.ini` (see `private.example.ini`). Optional built-in WiFi networks:
`src/wifi_secrets.example.h`. Neither `private.ini` nor `wifi_secrets.h` is ever
committed.

## Publishing a new version

1. `python sync_from_private.py` (only when you keep a separate private copy; it
   copies the source and checks that no WiFi names or passwords slipped in)
2. `cd HouseAlarmESP && pio run -e usb` (build)
3. `python update_firmware.py "short note"` (copies the build into `docs/`)
4. Commit and push; GitHub Pages serves it, and every board's ABOUT page offers it.

## Tests

Host tests, no board needed:

```
cd HouseAlarmESP
node tests/fileshelp_test.js
node tests/settingshelp_test.js
node tests/theme_test.js
g++ -std=c++17 -Wall -Wextra -Isrc tests/wifi_reset_test.cpp -o wifi_reset_test && ./wifi_reset_test
```
