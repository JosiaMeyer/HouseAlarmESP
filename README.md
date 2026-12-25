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
  Outdoor Alarm Status (GPIO 17) and Outdoor Alarm On/Off (GPIO 23, TOGGLE OUTDOOR ALARM ON/OFF) work the same.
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
| Switch Alarm On/Off | 19 | HIGH pulse of ALARM_TOGGLE_MS (05_ThisSystem.h, 3500 ms) per TOGGLE press |
| Outdoor Alarm Status | 17 | internal pull-up; contact to GND closed = ARMED, open = DISARMED (3.3 V only) |
| Outdoor Alarm On/Off | 23 | HIGH pulse of OUTDOOR_TOGGLE_MS (05_ThisSystem.h, 3500 ms) per TOGGLE press |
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
  momentary keyswitch zone matches the TOGGLE pulse. On the Paradox SP6000+
  used here, the zone is closed at rest and the pulse must **open** it for
  3 seconds (see "The alarm panel: Paradox SP6000+" below).

The firmware expects the following. Choose circuits that keep it this way, or
the page will show the opposite state.

| Signal | GPIO | Firmware expects |
|---|---|---|
| Alarm Status | 5 | pin pulled **LOW** = ARMED; left open (pull-up) = DISARMED |
| Outdoor Alarm Status | 17 | pin pulled **LOW** = ARMED; left open (pull-up) = DISARMED |
| Switch Alarm On/Off | 19 | pin goes **HIGH** for the pulse (3.5 s) |
| Outdoor Alarm On/Off | 23 | pin goes **HIGH** for the pulse (3.5 s) |
| Olarm On/Off | 25 | pin **HIGH** = ON, stays on |

### Inputs (alarm → ESP32): Alarm Status, Outdoor Alarm Status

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
today. Add a 2.2 kΩ pull-up to 3V3 on the contact, then 1 kΩ in series to the
GPIO with 100 nF from the GPIO to GND, to filter noise on long wires. Keep the
pull-up on the contact side of the 1 kΩ, so the GPIO goes to 0 V when the
contact closes.

**Option C: voltage divider (cheapest, not isolated).** Use 12 kΩ from the PGM
to the GPIO and 3.3 kΩ from the GPIO to GND. That gives about 3.0 V at 13.8 V,
and a 3.3 V zener across the 3.3 kΩ adds protection. The alarm COM must connect
to the ESP GND. This needs a +12 V-switching PGM, and the logic is **inverted**:
12 V present reads HIGH, which the firmware shows as DISARMED. Use it only if
you change the firmware.

### Outputs (ESP32 → alarm): Switch Alarm On/Off, Outdoor Alarm On/Off, Olarm On/Off

**Option A: relay module (simple, isolated).** The relay's NO contact goes
across the keyswitch zone (zone input and COM, with the panel's end-of-line
resistor wired the way the manual describes). Use a module that is
**active-HIGH** and works from **3.3 V**. Many cheap "5 V relay modules" are
active-LOW: they switch ON while the pin is LOW, which would arm or disarm the
alarm at every restart. Others don't switch reliably from 3.3 V. A short pulse
gives a relay contact very little wear. On the Paradox SP6000+, use the **NC**
contact instead of NO, so that the pulse opens the zone.

**Option B: PhotoMOS solid-state relay (recommended for a keyswitch zone).** It
comes in two types. A **normally open** (1 Form A) part, such as the AQY212EH,
TLP222A or G3VM-61A1, closes the zone during the pulse. A **normally closed**
(1 Form B) part, such as the **AQY412EH**, opens the zone during the pulse:
this is the one the Paradox SP6000+ needs. Both are silent, have no contact
wear, are isolated, and work either way round on the zone wires. Wire GPIO → 330 Ω → LED
anode, and LED cathode → ESP GND. The output pins go across the keyswitch zone,
just like a switch.

**Option C: optocoupler or NPN transistor (open-collector).** A PC817, or a
2N7000 / BC547 that pulls the zone to COM. It is cheap, but the transistor
version is **not isolated**: the alarm COM must connect to the ESP GND, and
polarity matters.

**Option D: 2N2222 NPN transistor (open-collector).** The same idea as the
transistor in Option C, with a part that is easy to find. Wire GPIO → 1 kΩ →
base, emitter → GND (and alarm COM), collector → the zone input, plus a 10 kΩ
pull-down from the GPIO to GND. When the GPIO is HIGH, about 2.6 mA flows into
the base and the transistor pulls the zone to COM. The 2N2222 handles 40 V and
600 mA, far more than a zone needs. Like Option C it is **not isolated**, and
polarity matters. TO-92 versions differ in pin order (EBC or CBE), so check
the datasheet of the part you buy. A 2N2222 can also replace the BC547 that
drives the Olarm relay.

**Option E: DC-SSR_200912 MOSFET module.** A ready-made board with two D4184
MOSFETs in parallel that connect **OUT−** to **DC−** when the signal pin is
HIGH (3.3–15 V). Wire GPIO → **Signal +**, ESP GND → **Signal GND**, zone Z →
**OUT−** and zone COM → **DC−**. Leave DC+ and OUT+ unconnected, because a zone
needs no load supply. Keep the 10 kΩ pull-down on the GPIO. It works the same
way as Options C and D, so it is also **not isolated**, and polarity matters.
It is built for 15 A loads, which is far more than a zone needs. It is a good
fit for switching 12 V DC power, for example the Olarm's supply. Its product
sheet is `docs/datasheets/DC-SSR_200912_MOSFET_module.pdf`, and the datasheet
of its MOSFET (Alpha & Omega AOD4184A, marked "D4184") is
`docs/datasheets/AOD4184A_AOS_MOSFET_datasheet.pdf`. The AOD4184A is rated
40 V, its gate turns on at 1.7–2.6 V, and it is fully specified only from 4.5 V
(under 9.5 mΩ). From a 3.3 V GPIO it is only partly on. That is plenty for a
zone's few mA, but **don't use a 3.3 V GPIO to switch high currents** with it.
The circuit inside the module is redrawn in the KiCad schematic ("DC-SSR_200912
MODULE: circuit inside"), from the tracing by
[ProtoSupplies](https://protosupplies.com/product/high-power-dual-mosfet-switch-module/):
TRIG → 100 Ω → both gates, 10 kΩ gate pull-down, 1.8 kΩ + LED to GND, drains to
OUT−, sources to VIN− (DC−), and OUT+ joined to VIN+. It has no flyback diode.

**Paradox SP6000+:** Options C, D and E, and the NO contact of Option A, all
**close** the zone. The SP6000+ keyswitch zone is closed at rest and must
**open** for the key press, so use Option B with the normally closed
**AQY412EH**, or the **NC** contact of a relay module (Option A).

**Olarm On/Off** stays ON, so if it switches the Olarm's power or an input that
carries real current, use a relay module (Option A) sized for that current.

### Good practice for all outputs

- Put a **10 kΩ pull-down** from each output GPIO to GND (or use a module that
  has one). While the ESP32 starts or updates, its pins float for a moment, and
  without the pull-down a relay can click and arm or disarm the alarm.
- Keep the ESP32 and the alarm wiring in one enclosure, and run the long cables
  only on the alarm side of the isolation.

### Powering the ESP32

There are two ways. This build uses the second one (see "4. Power supply"
below).

**From the alarm panel's AUX:** the panel's **AUX 12 V** has battery backup, so the ESP keeps working during a
power failure. Use a small 12 V → 5 V buck converter (for example MP1584 or
LM2596 modules) into the board's **5V** and **GND** pins, which draws about
1 W. This connects the ESP GND to the alarm COM, so the optocoupler inputs are
then only protected, not isolated. If you need full isolation, use an isolated
DC-DC converter of at least **2 W**, such as a B1205S-2W (12 V → 5 V), plus
470 µF on its output. The Wi-Fi draws short current peaks that a 1 W converter
can't supply.

**From a separate power supply:** a regulated **5 V** supply into the board's
**5V** and **GND** pins, through a **1 A slow-blow fuse**, with **470 µF**
across 5V and GND close to the board. The ESP is then fully separate from the
alarm, and it doesn't use any of the panel's AUX current. Don't feed the
**3V3** pin from a supply: that skips the board's own regulator, so any spike
from the supply goes straight into the chip.

## How it is implemented for this alarm system

The options above show what is possible. This section is the wiring for this
alarm system:

The KiCad schematic `Hardware/AlarmInterface/AlarmInterface.kicad_sch`
(also as `AlarmInterface.pdf`, with the parts list in
`AlarmInterface_BOM.csv`) shows this build, with all its components marked
FITTED. It also shows the alternative options from above, marked DNP (do not
populate).

- **Status to the ESP:** a PGM output on the alarm panel switches a **relay**.
  That relay's **C / NO / NC** contacts are free (dry: no voltage from the
  panel on them) and go to the ESP as its input.
- **Arm/disarm from the ESP:** the ESP sends a **3.5-second pulse** to a zone
  on the alarm panel. The zone is closed at rest, and the pulse opens it. The
  panel reads that zone, set up as a **momentary keyswitch** zone, and arms or
  disarms at each pulse.

```
 Alarm panel                                         ESP32
 PGM ──► relay coil     relay C / NO ──[input]──►   GPIO 5  Alarm Status   (Input)
 Zone (keyswitch) ◄──[PhotoMOS, N.C.]───────────    GPIO 19 Switch Alarm   (Output, 3.5 s pulse)
```

Outdoor Alarm Status (GPIO 17) and Outdoor Alarm On/Off (GPIO 23) are wired the same way, for
partition 2 (Outdoor Alarm) on panel zone Z2.

### The alarm panel: Paradox SP6000+

The alarm system is a **Paradox SP6000+** with:

- one **TM70** touch keypad and two **K32LCD+** keypads;
- three **ZX8SP** zone expanders, which take it to **32 zones** (8 on the
  panel board plus 3 × 8);
- one **PGM82** module, which adds **8 relay outputs** (PGMs);
- two **4-channel 12 V relay boards** on the other PGMs.

How the keypads are wired is in "5. Keypads" below, and the PGMs in
"6. PGMs: relay boards and PGM82".

The Paradox manuals are kept in `Hardware/Paradox/` on the computer only.
They are Paradox's documents, so they are not in git. The page numbers below
refer to the *SP+ Series Installation Guide* and *Programming Guide*.

**The keyswitch zone (for Switch Alarm On/Off):**

- The panel's zones are **closed at rest** (all the wiring in Figure 1, p. 12,
  uses normally closed contacts), and the panel reacts when a zone **opens**
  (Zone Timers, p. 27). That is why the output uses the normally closed
  **AQY412EH**: the zone stays closed, and the 3.5 s pulse opens it.
- **Momentary keyswitch** (p. 28): "turn the keyswitch to the ON position for
  **three seconds**, then turn it to the OFF position." The pulse is 3.5 s:
  the 3 s plus the default 600 ms zone timer (sections [041]–[044]).
- A keyswitch zone must be one of the **8 zones on the panel board
  (Z1–Z8)**. Keypad zones, ZX8SP zones and wireless zones can't be keyswitch
  zones (zone definitions, p. 22). The ZX8SP also doesn't support ATZ
  (its manual). Don't use an ATZ (doubled) zone for the keyswitch.
- Program the zone with **zone definition 26 = Keyswitch Momentary** in its
  section [001]–[032], and set its keyswitch options (Stay, Sleep, Arm only)
  as needed (p. 28).
- **End-of-line resistors** are **1 kΩ**. They are off by default, and are
  switched on for **all** hardwired zones at once in section [706] option 2
  (p. 27). If they are on, wire the 1 kΩ in series with the PhotoMOS output,
  as in "N.C., With EOL" in Figure 1.

**The status inputs (Alarm Status and Outdoor Alarm Status):**

- They come from **PGM82 relays 1 and 2**. The PGM82 has 8 **Form C relays**
  (24 V, 4 A) with free C / NO / NC contacts, so C and NO go **straight** to
  Input Option B, with no extra relay.
- **Relay 1 = PGM9** follows the **House Alarm** (partition 1): on at arming
  (event 02/12/01), off at disarming (02/11/01). It feeds Alarm Status (GPIO 5).
- **Relay 2 = PGM10** follows the **Outdoor Alarm** (partition 2): events
  02/12/02 and 02/11/02. It feeds Outdoor Alarm Status (GPIO 17).
- Program both as **steady** (PGM option 4 OFF) and **N.O.** (option 2 OFF)
  (PGM options, Programming Guide p. 25). Wiring: "6. PGMs" below.

**Power from the panel's AUX 12 V:** the SP6000+ supplies at most **1 A** from
AUX, and shuts down at 1.5 A (p. 8). BELL and AUX together must stay under
1.6 A. The keypads and expanders run from AUX. The ESP32 and its interface
**don't**: they have their own power supply (see "4. Power supply" below).
The maximum currents on AUX, from the manuals:

| Load | Maximum current |
|---|---|
| TM70 touch keypad (full brightness, with sounder) | 250 mA + 80 mA |
| 2 × K32LCD+ keypad | 2 × 86 mA (the K32LCD+ manual says up to 150 mA each) |
| 3 × ZX8SP zone expander | 3 × 28 mA |
| PGM82 (all 8 relays on) | 315 mA (about 40 mA per relay that is on) |
| 2 × 4-channel relay board, input side (7 inputs on, about 11 mA each) | about 80 mA |
| ESP32 interface | 0 mA (own power supply) |
| **Total, everything at maximum** | **about 980 mA** |

Everything at maximum at the same time is just under 1 A. In normal use, with
the TM70 dimmed and only one or two PGM82 relays on, it is about 0.7 A. The
general text of the guide (p. 11) also advises keeping AUX loads under 700 mA,
so measure the real AUX current once everything is connected. If it is too
high, the PGM82 (11–16 V) could run from the separate supply's 12 V instead,
but its 0 V must then join the panel's 0 V (the black combus wire). That also
joins the ESP's GND to the alarm, so the ESP is no longer isolated.

### 1. Status input: relay contact → GPIO 5 (Input Option B)

The relay contacts carry no voltage from the panel, so they can go straight to
the ESP. No optocoupler is needed: the relay itself separates the panel from
the ESP.

```
 Relay (switched by the PGM)                 ESP32
  C ─────────────────────────────────────────  GND
  NO ──────┬───────[ 1k ]───────┬────────────  GPIO 5  (Alarm Status)
           │                    └─[ 100 nF ]─  GND
           └─[ 2.2k ]────────────────────────  3V3     (pull-up)
```

- **Order matters:** the 2.2 kΩ pull-up goes on the **relay side** of the
  1 kΩ. When the contact closes, it pulls that point to 0 V, and the GPIO
  follows through the 1 kΩ (the GPIO draws almost no current), so it reads
  **0 V**. If the pull-up were on the GPIO side, the 2.2 kΩ and 1 kΩ would form
  a voltage divider: the GPIO would only drop to about 3.3 V × 1k / 3.2k ≈
  **1.0 V**, which is above the 0.8 V the ESP32 needs to be sure of a LOW.

- **NO or NC?** The firmware shows **ARMED when the contact is closed**. Use
  the contact that is closed while the system is armed:
  - if the PGM switches the relay **on** when armed, use **C and NO**;
  - if the PGM switches the relay **off** when armed, use **C and NC**.
- **2.2 kΩ pull-up:** gives the contact about 1.5 mA. The ESP's internal
  pull-up gives only about 0.07 mA, which is too little for many relay contacts
  to make reliable contact, and too weak for a long cable.
- **1 kΩ and 100 nF:** filter spikes picked up on the cable. Keep the cable
  short, or use twisted pair. For runs longer than about 10 m, use the
  optocoupler circuit (Input Option A) instead.
- **Relay coil:** if the relay is a separate relay and not a ready-made relay
  module, put a 1N4007 diode across its coil (cathode to the + side). It stops
  the voltage spike when the PGM switches the coil off.
- GPIO 5 is a strapping pin. If it is held LOW while the ESP starts (when the
  system is armed), this only changes an SDIO timing setting that this project
  doesn't use, so the ESP still starts normally.

### 2. Arm/disarm output: GPIO 19 → 3.5-second pulse → zone (Output Option B)

A **normally closed PhotoMOS** solid-state relay takes the place of a
keyswitch on the zone. At rest its output is closed, so the zone is closed
(normal). While GPIO 19 is HIGH (3.5 s), its output opens the zone, and the
panel reads that as one keyswitch press.

```
 ESP32                          AQY412EH (normally closed)        Alarm panel (SP6000+)
 GPIO 19 ──[ 330R ]──┬── 1 LED +          out 4 ──────────────  Zone Z1..Z8
                   [ 10k ]                                       (on the panel board)
 GND ────────────────┴── 2 LED -          out 3 ──────────────  Zone COM (C)
```

- Use one of the **zones on the panel board (Z1–Z8)**, programmed as
  **Keyswitch Momentary** (zone definition 26). If EOL resistors are switched
  on (section [706] option 2), put a **1 kΩ** in series with the PhotoMOS
  output. The PhotoMOS works either way round on the zone wires.
- **330 Ω:** gives about 6 mA. The AQY412EH needs at most 3 mA to open.
- **Part to order:** **AQY412EH** (DIP-4, through-hole). AQY412EHA, -EHAX and
  -EHAZ are the surface-mount versions. It has the same pins as the AQY212EH:
  1 = LED +, 2 = LED −, 3 and 4 = output.
- **10 kΩ pull-down:** keeps the LED off while the ESP restarts or updates, so
  the zone stays closed and a restart can never arm or disarm the alarm. If
  the ESP has no power at all, the zone also stays closed.
- **Pulse length:** set by `ALARM_TOGGLE_MS` in `05_ThisSystem.h` (3500 ms).
  The Paradox manual asks for the key to be ON for 3 seconds, and the zone
  timer adds 600 ms by default. For the Outdoor Alarm output it is
  `OUTDOOR_TOGGLE_MS`.

### The fitted PhotoMOS: AQY412EH (normally closed)

The schematic uses the **AQY412EH** for U2 and U3. Its datasheet is
`docs/datasheets/AQY41xEH_AQY412EH_Panasonic_datasheet.pdf` (Panasonic GU-E
1 Form B family; the AQY412EH is the 60 V part).

| Item | AQY412EH (Panasonic) | Needed here |
|---|---|---|
| Type | PhotoMOS, 1 Form B (normally closed) | Zone closed at rest, opened by the pulse |
| Package | DIP-4 (AQY412EHA = surface mount) | DIP-4 for the schematic footprint |
| Output voltage, max | 60 V (peak AC / DC) | Zone voltage, about 12–14 V |
| Output current, max | 550 mA continuous, 1.5 A peak | A few mA for a zone input |
| On resistance (LED off) | 1 Ω typical, 2.5 Ω max | Low enough for any zone |
| LED current to open | 1.4 mA typical, **3 mA max** | About 6 mA from GPIO 19/23 through 330 Ω |
| LED current at which it closes again | 0.4 mA min, 1.3 mA typical | The 10 kΩ pull-down holds the LED at 0 mA |
| LED forward voltage | 1.14 V typical at 5 mA, 1.5 V max | Fine for 3.3 V |
| LED current, absolute max | 50 mA | About 6 mA |
| Isolation, input to output | 5,000 V AC (reinforced) | Isolates the ESP from the alarm |
| Operating temperature | −40 to +85 °C | Indoor alarm box |

### Normally open PhotoMOS relays: TLP222A and AQY212EH compared

These **normally open** parts close the zone during the pulse. They suit a
panel whose keyswitch zone is open at rest, but **not the Paradox SP6000+**.
They have the same DIP-4 pin layout as the AQY412EH: 1 = LED +, 2 = LED −,
3 and 4 = output. The datasheets are in `docs/datasheets/`:

- `TLP222A_Toshiba_datasheet.pdf` (Toshiba, revision 2002-04-25)
- `AQY21xEH_AQY212EH_Panasonic_datasheet.pdf` (Panasonic GU-E family,
  ASCTB126E 2012-01; the AQY212EH is the 60 V part)

| Item | TLP222A (Toshiba) | AQY212EH (Panasonic) | Needed here |
|---|---|---|---|
| Type | Photorelay, 1 Form A (normally open) | PhotoMOS, 1 Form A (normally open) | Normally open |
| Package | DIP-4 | DIP-4 (AQY212EHA = surface mount) | DIP-4 for the schematic footprint |
| Output voltage, max | 60 V | 60 V (peak AC / DC) | Zone voltage, about 12–14 V |
| Output current, max | 500 mA | 550 mA continuous, 1.5 A peak (100 ms) | A few mA for a zone input |
| On resistance | 1 Ω typical, 2 Ω max | 0.85 Ω typical, 2.5 Ω max | Low enough for any zone |
| LED current to switch on | 1.6 mA typical, **3 mA max** | 1.2 mA typical, **3 mA max** | About 6 mA from GPIO 19/23 through 330 Ω |
| Recommended LED current | 5–25 mA | 5–10 mA | 330 Ω (R8, R10) gives about 6 mA |
| LED forward voltage | 1.15 V typical (10 mA) | 1.25 V typical, 1.5 V max | Fine for 3.3 V |
| LED current, absolute max | 50 mA | 50 mA | About 6 mA |
| Turn-on / turn-off time | 0.8 ms / 0.1 ms typical | 1 ms / 0.05 ms typical | Much faster than the pulse |
| Off-state leakage | 1 µA max | 1 µA max | Too small for a zone to notice |
| Isolation, input to output | 2,500 Vrms | 5,000 V AC (reinforced) | Both isolate the ESP from the alarm |
| Operating temperature | −40 to +85 °C | −40 to +85 °C | Indoor alarm box |
| Availability | Toshiba lists it as **end of life** | In production | Prefer the AQY212EH for new builds |

**Choice, for a panel that needs a normally open contact:** both work. The
**AQY212EH** is the better buy: it is still in production, has more isolation
and slightly lower on resistance. With **330 Ω** the LED gets about 6 mA:
twice the 3 mA it needs to switch, inside the 5–10 mA Panasonic recommends,
and well within what an ESP32 pin can supply.

### Testing a "P222A" (TLP222A) bought online

Toshiba usually prints its photorelays without the "TL" in front, so a chip
marked **P222A** is sold as a TLP222A. Online shops such as AliExpress sometimes list it as a TI part, but the
TLP222A is made only by Toshiba. Because it is end of life, cheap online stock
may be old, used, re-marked or copied parts. Test each one before you fit it:

1. Fit the chip in a breadboard. Pin 1 is next to the dot on the top.
2. Connect **3.3 V → 330 Ω → pin 1** (LED +), and **pin 2 → GND** (LED −).
   Leave the 3.3 V disconnected for now.
3. Set a multimeter to the ohms range and connect it to **pins 3 and 4**.
4. **LED off** (3.3 V disconnected): the meter must show open (OL).
5. **LED on** (3.3 V connected): the meter must show **less than about 2 Ω**.
6. Connect and disconnect the 3.3 V a few times. The reading must switch
   cleanly every time.

A part that stays open, reads much more than 2 Ω, or does not switch back off
is faulty or a poor copy: do not use it.

The normally closed **AQY412EH** can be tested the same way, but the readings
are the other way round: **below about 2.5 Ω with the LED off**, and **open
(OL) with the LED on**. Buy a few spares, or buy the
AQY212EH from a proper supplier (for example RS, Mouser or Communica).

### 3. Steps to put it into use

1. **Program the panel** (installer menu, see "The alarm panel: Paradox
   SP6000+" above):
   - set PGM82 relay 1 (PGM9) and relay 2 (PGM10) to switch on, steady, when
     partition 1 and partition 2 are **armed** (see "6. PGMs");
   - set the zone used by the ESP, one of Z1–Z8 on the panel board, to zone
     definition **26 = Keyswitch Momentary**.
2. **Wire the status input** (section 1) and check the ALARM page: arm the
   panel by keypad, and *Alarm Status (Input GPIO 5)* should show **ARMED**.
   Disarm it, and it should show **DISARMED**. If it shows the opposite, move
   the wire from NO to NC (or NC to NO).
3. **Wire the arm/disarm output** (section 2). Press **TOGGLE ALARM ON/OFF** on
   the ALARM page: the panel should arm, and Alarm Status should change to
   ARMED a moment later. Press it again to disarm.
4. Check the **General Log**: every press ("Switch Alarm On/Off pressed on
   ALARM") and every status change ("Alarm Status ARMED / DISARMED") is
   recorded.

**Parts for the House Alarm and the Outdoor Alarm:**
- for each of the 2 status inputs: 1 kΩ, 2.2 kΩ, 100 nF (and a 1N4007 if the
  relay is a separate relay);
- for each of the 2 pulse outputs: an **AQY412EH** (normally closed,
  through-hole), 330 Ω, 10 kΩ.

**Olarm On/Off (GPIO 25)** stays switched ON. Its circuit depends on what it
controls: a PhotoMOS for a signal input, or an active-HIGH relay module for
power.

### 4. Power supply: a separate supply, not the alarm AUX

The ESP32 and its interface run from a **separate power supply**, not from
the alarm panel's AUX. The supply has three outputs, each with its own switch
and a **5 A fuse**:

| Output | Rating | Used for |
|---|---|---|
| 12 V | 7.7 A | The Olarm relay coil (K1) and the relay side (JD-VCC) of the two PGM relay boards, through fuse F2 |
| 5 V | 7.7 A | The ESP32 DevKit's **5V** pin, through fuse F1 |
| 3.3 V | 6 A | **Not used** |

```
 Power supply                                              ESP32 DevKit
 5 V  ──[switch]──[5 A fuse]──[ F1: 1 A slow-blow ]──┬────  5V
                                                     = 470 µF 10 V
 0 V  ───────────────────────────────────────────────┴────  GND
 12 V ──[switch]──[5 A fuse]──[ F2: 500 mA slow-blow ]────  Olarm relay coil (+12V)
                                                         └──  JD-VCC of PGM relay boards 1 and 2
```

- **The extra fuses (F1, F2):** the 5 A fuses protect the power supply. They
  don't protect the thin wires or the board: the ESP needs only about 0.2 A,
  so a short could heat the wires a lot before a 5 A fuse blows. Fit F1
  (**1 A slow-blow, T1A**) and F2 (**500 mA slow-blow, T500mA**) close to the
  supply's terminals. Slow-blow, so that the 470 µF charging at switch-on
  doesn't blow them.
- **470 µF 10 V** across 5V and GND, close to the DevKit: it covers the short
  current peaks when the Wi-Fi transmits.
- **Why not the 3.3 V output:** the DevKit's **3V3** pin skips the board's own
  regulator, so any spike or noise from the supply goes straight into the
  ESP32. The 5V pin goes through the regulator.
- **Common 0 V:** the 5 V and 12 V outputs must share their 0 V, because the
  Olarm relay's transistor switches the 12 V coil to the ESP's GND. In this
  supply the 0 V of all three outputs is already joined (checked), and it is
  not connected to the alarm's 0 V.
- **Keep it apart from the alarm:** don't connect the supply's 0 V to the
  alarm's COM / 0 V. The fitted circuits (relay contacts in, PhotoMOS and relay
  out) keep the ESP fully isolated from the panel. Input Option C (the voltage
  divider) would join them, so don't use it with this supply.
- **Before you connect the ESP:** switch on and measure the 5 V output. It
  should be between **4.9 V and 5.25 V**.
- **USB:** switch the 5 V off before you plug in a USB cable, for example for a
  firmware upload.

**When the mains fails:** the power supply has no battery of its own. It runs
from the house's **solar system**, so the ESP keeps working for as long as the
solar system supplies power. The alarm panel has its **own battery**, so the
alarm keeps working even if the ESP goes off. The status relays (PGM82) are on
the alarm's side, so they don't depend on this supply. The coils of the two
PGM relay boards **do** run from this supply: while it is off, those relays
can't switch what they are connected to. If the solar system ever shuts down, the ESP restarts by itself when
the power comes back.

### 5. Keypads: TM70 and 2 × K32LCD+

The keypad wiring has its own KiCad schematic:
`Hardware/Keypads/Keypads.kicad_sch` (also as `Keypads.pdf`, with the parts
list in `Keypads_BOM.csv`). It comes from the SP6000+ board drawing
(*SP+ Series Installation Guide*, p. 8) and the TM70 and K32LCD+ install
guides.

All keypads connect **in parallel** to the same four wires, the **combus**:

| Keypad wire | Panel terminal | What it does |
|---|---|---|
| RED | **AUX +** | +12 V power |
| BLK | **AUX −** | 0 V |
| GRN | **GRN** | Data |
| YEL | **YEL** | Data / clock |

The panel has these four signals in two places, joined on the board:

- the **screw terminals** in the bottom row (`… BELL + − | AUX + − | GRN | YEL | Z1 …`);
- a small 4-pin **SERVICE KEYPAD** connector. The guide's drawing labels its
  pins **+ AUX − GRN YEL**: pin 1 AUX +, pin 2 AUX −, pin 3 GRN, pin 4 YEL.

```
 SP6000+ panel                                Keypads
                  TM70 service cable:
                  4-pin plug               5-pin plug
 SERVICE KEYPAD   1 + AUX ──────────────────  RED           ┐
 connector        2 − AUX ──────────────────  BLK           │  TM70
                  3 GRN   ──────────────────  GRN           │  (keypad 1)
                  4 YEL   ──────────────────  YEL           │
                  NC      ──────────────────  WHITE (Blue)  ┘

 Screw terminals  AUX +   ──────────────────  RED           ┐
                  AUX −   ──────────────────  BLK           │  K32LCD+ #1 (keypad 2)
                  GRN     ──────────────────  GRN           │  and, in parallel,
                  YEL     ──────────────────  YEL           ┘  K32LCD+ #2 (keypad 3)
```

**Keypad 1: TM70 on the SERVICE KEYPAD connector**

- It connects through the **TM70 service cable**: a home-made cable with a
  **5-pin plug** on the TM70 end and a **4-pin plug** on the panel's SERVICE
  KEYPAD connector. RED, BLK, GRN and YEL go through to the panel.
- The 5th wire is the TM70's keypad zone. The TM70's own wire for it is blue,
  but the cable has no blue wire, so **WHITE** is used: it is written as
  **WHITE (Blue)**. It is on pin 5 of the 5-pin plug, and for now it is
  **NC (not connected)** at the 4-pin end, so the TM70 keypad zone is not
  used yet.
- If the cable is ever unavailable, the TM70 can go on the screw terminals
  instead: they carry the same four signals.
- **Measure before you plug in.** The drawing shows the pin order, but not
  which way round the connector sits on your board. With the panel on, put the
  meter's black probe on the **AUX −** screw terminal: the **+ AUX** pin shows
  about **13.8 V**, and the pin next to it 0 V. A plug the wrong way round puts
  12 V on the data wires and can damage the keypad.
- Use **18 AWG (about 0.8 mm²)** wire. Thinner wire is allowed only if the cable
  feeds just this keypad and is shorter than **30 m**. The TM70 draws up to
  250 mA + 80 mA for the sounder, and the voltage drop on the cable must stay
  under **1.0 V**.
- After power-up, the TM70's screen shows the bus voltage at the bottom right.
  It must be **above 11.5 V**.

**Keypads 2 and 3: K32LCD+ on the screw terminals**

- The four combus wires go to the terminal block on the back of the keypad's
  board (Figure 3 of the K32LCD+ guide). Read the print on the board for the
  terminal order.
- Each K32LCD+ can have its own cable to the panel, or the cable can loop from
  one keypad to the next.
- It works on 9–16 V and draws at most **150 mA**.
- **ZX1** is its keypad zone input (optional). **PGM** is a keypad output,
  which this system doesn't use.

**Keypad zones (optional):** each K32LCD+ can have one zone, for example a door
contact next to the keypad.

- Wire the normally closed contact between the zone input (K32LCD+: ZX1) and
  **BLK**. The TM70's zone, WHITE (Blue) in the TM70 service cable, is NC at
  the 4-pin end for now.
- If end-of-line resistors are on (section [706] option 2), add the **1 kΩ** in
  series with the contact.
- Give the keypad its zone number: **[ENTER]** → installer code → hold **[★]**
  for 3 seconds → 2-digit zone number (01–32) → **[ENTER]** (p. 15). Then
  program that zone like any other zone.
- If you don't use the zone, leave the wire unconnected.

**Limits and safety:**

- Switch off the mains (the PA1647) **and** disconnect the battery before you
  wire anything.
- A keypad can be at most **76 m** from the panel, and all bus cable together
  at most **230 m**. Up to 15 bus modules (keypads and expanders).
- The keypads run from the panel's AUX (1 A maximum). They are in the AUX
  table under "The alarm panel: Paradox SP6000+".

### 6. PGMs: relay boards and PGM82

The wiring of every PGM is drawn in `Hardware/PGMs/PGMs.kicad_sch` (PDF:
`Hardware/PGMs/PGMs.pdf`).

| PGM | Output | Wired to |
|---|---|---|
| PGM1 to PGM4 | Panel PGM1 to PGM4 | Relay board 1, IN1 to IN4 |
| PGM5 | Panel RELAY | Not used |
| PGM6, PGM7, PGM8 | PGM terminal of ZX8SP A, B, C | Relay board 2, IN1 to IN3 (IN4 spare) |
| PGM9 | PGM82 relay 1 | ESP32 Alarm Status (GPIO 5), C + NO |
| PGM10 | PGM82 relay 2 | ESP32 Outdoor Alarm Status (GPIO 17), C + NO |
| PGM11 to PGM16 | PGM82 relays 3 to 8 | Not used |

**The relay boards** are 4-channel modules with **SRD-12VDC-SL-C** relays
(contacts 10 A 250 V AC / 10 A 30 V DC). Each input works like this:
VCC → 1 kΩ → optocoupler LED → indicator LED → IN. The relay switches **on
when IN is pulled to 0 V**. The data sheet says "active HIGH", but its own
schematic shows active LOW, and that is how this wiring uses it.

```
 Alarm side                               Relay board            Separate PSU side
 AUX + (13.8 V) ──────────────────────── VCC  (input header)
 PGM1..PGM4 / ZX8SP PGM ─────────────── IN1..IN4                JD-VCC ── +12 V (after F2)
 (active PGM = 0 V)                      GND (input header):    GND    ── PSU 0 V
                                         NOT connected          jumper VCC-JDVCC: REMOVED
 AUX - : not connected to the relay boards
```

- **Isolated, on two conditions.** The input side (VCC, IN) is powered by the
  alarm's AUX, and the relay side (JD-VCC, GND) by the separate 12 V supply.
  The optocouplers keep them apart only if the **JD-VCC jumper is removed**
  and the **GND pin of the input header stays unconnected**. That GND pin is
  the relay side's 0 V. If it were joined to the alarm's 0 V, the alarm would
  be joined to the PSU 0 V, which is also the ESP's GND.
- **Check list for both relay boards:**
  - **Done:** yellow VCC–JD-VCC jumper removed (checked 25 Dec 2026).
  - **Still to check:** the **GND pin of the 6-pin input header** is **not
    connected** to anything. Check it on both boards, with a meter if
    needed: there must be no continuity between that pin and the alarm's
    AUX − / COM.
- **The PGMs must switch to 0 V (negative trigger).** That is the default:
  keep section **[277] options 1 to 3 OFF** (Programming Guide p. 25), and the
  PGM jumper JP2 on the panel board on **−**. The ZX8SP PGM is always negative trigger
  (50 mA, open collector). With a positive trigger, the relays wouldn't switch.
- **Current per input:** (13.8 V − about 1.2 V − about 2 V) / 1 kΩ ≈ **11 mA**,
  about 11.3 mA at 14.5 V while the battery charges. That is well within the
  PGMs (PGM1 and PGM2 150 mA, PGM3 and PGM4 100 mA, ZX8SP 50 mA). All 7
  inputs on draw about 80 mA from AUX (in the AUX table above).
- **Relay coils:** about 30 mA each at 12 V, so 7 relays draw about 210 mA
  from the separate supply. With the Olarm relay, that is about 240 mA through
  F2 (500 mA).
- **The relay contacts don't switch anything yet.** Relay board 1 K1–K4 and
  relay board 2 K1–K3 are wired to their PGMs but have no load: they are spare
  for later. Their PGMs don't need any events programmed until then.
- **PGM82 relays 1 and 2** go straight to the interface's status inputs
  (`AlarmInterface` J4 and J5, 1 = C, 2 = NO). The PGM82 runs from the combus
  (AUX), so the status signals don't depend on the separate supply.

**Programming the PGM82 relays** (sections from the PGM formula: activation
220 + 2(n − 1), options 260 + n, delay 280 + n):

| Relay | PGM | Activation | Deactivation | Options | Delay |
|---|---|---|---|---|---|
| 1 | PGM9 | [236] = 02/12/01 (arm partition 1) | [237] = 02/11/01 (disarm partition 1) | [269]: [2] OFF (N.O.), [4] OFF (steady) | [289] = 000 |
| 2 | PGM10 | [238] = 02/12/02 (arm partition 2) | [239] = 02/11/02 (disarm partition 2) | [270]: [2] OFF (N.O.), [4] OFF (steady) | [290] = 000 |

A delay of 000 means the relay stays on until the deactivation event. The
PGM82's own manual names other sections for the delay; check after
programming that the relay follows arming and disarming.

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
