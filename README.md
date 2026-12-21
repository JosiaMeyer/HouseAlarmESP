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

## Connecting to a 12 V alarm system

The ESP32 pins work at **3.3 V**. Never connect 12 V to a GPIO pin, because it
destroys the chip. A "12 V" alarm panel also runs at about 13.8 V, and up to
14.5 V while its battery charges, so plan every circuit for **15 V**.

Before you choose a circuit, check two things in the panel's installer manual:

- **Status outputs (PGM):** how does the panel signal ARMED? It can be a relay
  contact with no voltage on it (a "dry" contact), an open-collector output that
  switches to 0 V (COM / negative), or an output that switches to +12 V.
- **Arm/disarm input:** most panels arm or disarm through a zone set up as a
  **keyswitch** zone (momentary or latching), or through a PGM input. A
  momentary keyswitch zone matches the 1-second TOGGLE pulse.

The firmware expects the following. Choose circuits that keep it this way, or
the page will show the opposite state.

| Signal | GPIO | Firmware expects |
|---|---|---|
| Alarm Status | 5 | pin pulled **LOW** = ARMED; left open (pull-up) = DISARMED |
| Camera Status | 17 | pin pulled **LOW** = ARMED; left open (pull-up) = DISARMED |
| Switch Alarm On/Off | 19 | pin goes **HIGH** for the pulse (1 s) |
| Camera On/Off | 23 | pin goes **HIGH** for the pulse (1 s) |
| Olarm On/Off | 25 | pin **HIGH** = ON, stays on |

### Inputs (alarm → ESP32): Alarm Status, Camera Status

**Option A: optocoupler (recommended).** Use a PC817 or similar, or a ready-made
"PC817 12 V to 3.3 V isolation board". The 12 V side and the ESP side share no
wires, so spikes and wiring faults on the long alarm cables can't reach the ESP.
It works with every PGM type.

```
 Alarm side (12 V)                         ESP side (3.3 V)
 +12V / PGM ──[ 2.2k ]──┬──► LED anode     collector ──── GPIO 5  (internal pull-up,
                        │   PC817                         or 10k to 3V3)
                 1N4148 ┴ (reverse)        emitter  ──── ESP GND
 PGM / COM ─────────────┴──► LED cathode
```

- 2.2 kΩ gives about 5 mA at 13.8 V, enough for the PC817 and only about 0.1 W
  in the resistor.
- The 1N4148 across the LED, cathode to the anode, protects the LED if the wires
  are swapped.
- For a PGM that switches to 0 V, wire +12 V (AUX) → resistor → LED → PGM. For a
  PGM that switches to +12 V, wire PGM → resistor → LED → COM.
- When the PGM is active, the LED is on, the transistor conducts and the GPIO
  reads **LOW = ARMED**. This matches the firmware.

**Option B: dry relay contact.** If the panel has a relay PGM, or you add a
small 12 V relay driven by the PGM, wire the relay's normally open (NO) contact
between the GPIO and the ESP GND. That is exactly what the firmware expects
today. Add 1 kΩ in series and 100 nF from the GPIO to GND to filter noise on long
wires.

**Option C: voltage divider (cheapest, not isolated).** Use 12 kΩ from the PGM
to the GPIO and 3.3 kΩ from the GPIO to GND. That gives about 3.0 V at 13.8 V,
and a 3.3 V zener across the 3.3 kΩ adds protection. The alarm COM must connect
to the ESP GND. This needs a +12 V-switching PGM, and the logic is **inverted**:
12 V present reads HIGH, which the firmware shows as DISARMED. Use it only if
you change the firmware.

### Outputs (ESP32 → alarm): Switch Alarm On/Off, Camera On/Off, Olarm On/Off

**Option A: relay module (simple, isolated).** The relay's NO contact goes
across the keyswitch zone (zone input and COM, with the panel's end-of-line
resistor wired the way the manual describes). Use a module that is
**active-HIGH** and works from **3.3 V**. Many cheap "5 V relay modules" are
active-LOW: they switch ON while the pin is LOW, which would arm or disarm the
alarm at every restart. Others don't switch reliably from 3.3 V. A 1 s pulse
gives a relay contact very little wear.

**Option B: PhotoMOS solid-state relay (recommended for a keyswitch zone).** For
example an AQY212, TLP222A or G3VM-61A1. It is silent, has no contact wear, is
isolated, and works either way round on the zone wires. Wire GPIO → 470 Ω → LED
anode, and LED cathode → ESP GND. The output pins go across the keyswitch zone,
just like a switch.

**Option C: optocoupler or NPN transistor (open-collector).** A PC817, or a
2N7000 / BC547 that pulls the zone to COM. It is cheap, but the transistor
version is **not isolated**: the alarm COM must connect to the ESP GND, and
polarity matters.

**Olarm On/Off** stays ON, so if it switches the Olarm's power or an input that
carries real current, use a relay module (Option A) sized for that current.

### Good practice for all outputs

- Put a **10 kΩ pull-down** from each output GPIO to GND (or use a module that
  has one). While the ESP32 starts or updates, its pins float for a moment, and
  without the pull-down a relay can click and arm or disarm the alarm.
- Keep the ESP32 and the alarm wiring in one enclosure, and run the long cables
  only on the alarm side of the isolation.

### Wiring chosen for this installation

The panel's status outputs are **dry contacts** (relay contacts with no voltage
on them). Arm/disarm uses a zone set up as a **momentary keyswitch**, driven by a
**1-second pulse**.

**Status inputs: wire the dry contact directly (Input Option B).** A dry contact
is already isolated from the panel, so no optocoupler is needed.

```
 Panel status relay                         ESP32
  C (common) ──────────────────────────────  GND
  NO ────────[ 1k ]───────────┬────────────  GPIO 5  (Alarm Status)
                              ├──[ 2.2k ]──  3V3     (extra pull-up)
                              └──[ 100n ]──  GND
```

- Use the contact that **closes when the system is ARMED**. That is usually C
  and NO, when the relay pulls in on arm. Closed reads LOW, which shows ARMED.
  If your panel's relay works the other way round, use C and NC.
- The **2.2 kΩ pull-up** gives the contact about 1.5 mA. The ESP's internal
  pull-up gives only about 0.07 mA, which is too little for many relay contacts
  to make reliable contact, and too weak for a long cable.
- The **1 kΩ and 100 nF** filter spikes picked up on the cable. Keep the cable
  short, or use twisted pair. For runs longer than about 10 m, use the
  optocoupler circuit instead.
- Camera Status (GPIO 17) is wired the same way.
- GPIO 5 is a strapping pin. If it is held LOW while the ESP starts (when the
  system is armed), this only changes an SDIO timing setting that this project
  doesn't use, so the ESP still starts normally.

**Arm/disarm outputs: use a PhotoMOS relay across the keyswitch zone (Output
Option B).**

```
 ESP32                         AQY212EH / TLP222A                Panel
 GPIO 19 ──[ 470R ]──┬── 1 LED +         out 4 ─────────────  Zone Z (keyswitch)
                     │                                         (EOL resistor as the
         10k pull-down                                          panel manual shows)
                     │
 GND ────────────────┴── 2 LED -         out 3 ─────────────  Zone COM
```

- The PhotoMOS takes the place of the keyswitch, so wire it, and the
  end-of-line resistor, exactly as the panel manual shows for a keyswitch.
- 470 Ω gives about 4 mA, and the AQY212 or TLP222A needs only about 3 mA to
  switch on.
- The **10 kΩ pull-down** keeps the zone from triggering while the ESP restarts
  or updates.
- The 1-second pulse is `ALARM_TOGGLE_MS` in `05_ThisSystem.h`. Most panels need
  a keyswitch to be closed for about 0.3–0.5 s, so 1 s is safe. If the panel
  misses a press, make it longer.
- Camera On/Off (GPIO 23) is wired the same way, if the camera system also has
  a momentary input.

**Olarm On/Off (GPIO 25)** stays ON. Choose its circuit once you know what it
switches: a PhotoMOS for a signal input, or an active-HIGH relay module for
power.

**Parts per connection:** 2 status inputs × (1 kΩ, 2.2 kΩ, 100 nF), and
2 keyswitch outputs × (AQY212EH or TLP222A, 470 Ω, 10 kΩ).

### Powering the ESP32 from the alarm panel

The panel's **AUX 12 V** has battery backup, so the ESP keeps working during a
power failure. Use a small 12 V → 5 V buck converter (for example MP1584 or
LM2596 modules) into the board's **5V** and **GND** pins, which draws about
1 W. This connects the ESP GND to the alarm COM, so the optocoupler inputs are
then only protected, not isolated. If you need full isolation, use an isolated
DC-DC converter of at least **2 W**, such as a B1205S-2W (12 V → 5 V), plus
470 µF on its output. The Wi-Fi draws short current peaks that a 1 W converter
can't supply.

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
