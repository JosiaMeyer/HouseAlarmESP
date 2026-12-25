// =============================================================================
// 24_VersionHistory.cpp — /VersionHistory.txt on the FILES page (1.12.2)
// =============================================================================
// The history of every firmware version and what it brought, newest first.
// The text lives in the firmware (below); SetupVersionHistory() writes it to
// SPIFFS at start when the file is missing or was written by another version,
// so after every update FILES -> VersionHistory.txt shows the current list.
// Deleting the file on FILES is harmless: it is written again at the next start.
//
// MAINTAIN: with every FW_VERSION bump, add a new block at the TOP of
// VERSION_HISTORY (version, date, one line per change, plain words).
// =============================================================================

#include <Arduino.h>
#include "all_includes.h"

static const char* VH_FILE = "/VersionHistory.txt";

static const char VERSION_HISTORY[] PROGMEM = R"TXT(
0.1.12  (21 Dec 2026)
- ABOUT page: after INSTALL FROM GITHUB (or GO BACK) the status said
  "restarting" and kept saying so, although the device had restarted.
  The page now waits for the device to come back and reloads itself,
  so it shows the new Installed Firmware.
- ALARM page: the Switch Alarm On/Off and Camera On/Off pulses are now
  3.5 seconds (were 1 second).  The Paradox SP6000+ needs a momentary
  keyswitch zone to be held for 3 seconds.
- ALARM page: "Camera" is now called "Outdoor Alarm" (partition 2 of
  the Paradox): Outdoor Alarm Status (GPIO 17), Outdoor Alarm On/Off
  (GPIO 23) and the button TOGGLE OUTDOOR ALARM ON/OFF.

0.1.11  (21 Dec 2026)
- ALARM page: each row shows Input or Output and its GPIO pin in
  brackets, e.g. "Alarm Status (Input GPIO 5)",
  "Olarm On/Off (Output GPIO 25)".

0.1.10  (15 Dec 2026)
- ALARM page: new button TOGGLE ALARM ON/OFF (like the one on HOME).
  Each press gives a pulse on output GPIO 19: Switch Alarm On/Off shows
  ON (green) for the pulse time (ALARM_TOGGLE_MS, 1 second), then OFF
  (grey).  Each press is logged.
- ALARM page: Alarm Status follows input GPIO 5 (internal pull-up):
  contact closed to GND = ARMED (green), open = DISARMED (grey).
  Each change is written to the General Log.
- ALARM page: Camera Status (input GPIO 17) and Camera On/Off (output
  GPIO 23, button TOGGLE CAMERA ON/OFF, CAMERA_TOGGLE_MS 1 second) work
  the same as Alarm Status and Switch Alarm On/Off.
- ALARM page: Olarm On/Off (output GPIO 25, button TOGGLE OLARM ON/OFF):
  each press switches it ON (green) or OFF (grey) and it stays so;
  OFF after a restart.  Each switch is logged.

0.1.9  (15 Dec 2026)
- CHECK FOR UPDATE / INSTALL use less memory: only the two Let's Encrypt
  root certificates that GitHub uses are kept (were five).  After the
  device had run for some hours the check could fail with "connection
  refused"; when memory is short it now says so.
- ALARM page: the heading ALARM is now above DESCRIPTIONS / INSTANT VALUES.

0.1.8  (15 Dec 2026)
- New ALARM button between HOME and REPORTS; its page shows the
  heading ALARM.
- ALARM page: a table like HOME with the rows Alarm Status and
  Switch Alarm On/Off (not linked to inputs / outputs yet).

0.1.7  (15 Dec 2026)
- NETWORK table: the User input column is 3 characters wider.

0.1.6  (14 Dec 2026)
- "Search for devices on the network" now works: it scans when you switch
  it on and once every night after midnight.  The devices are kept in
  IPAddresslist.txt (FILES) and shown in a table on NETWORK, where you can
  type your own text under "User input" and SAVE it.
- The Name column was removed from the table and the file, and the
  device names are no longer looked up.
- NETWORK table: the IP address stays on one line, and the column
  "Detected during last scan" is now a narrow "Det" column.
- The Other column was removed from the table and the file.
- NETWORK table: the Mac address column is a little wider.

0.1.5  (14 Dec 2026)
- New NETWORK button between REPORTS and OTHER.  The network details
  (WiFi, signal, IP, gateway, mDNS, MAC) moved there from ABOUT.

0.1.4  (13 Dec 2026)
- SETTINGS: new OFF / ON switch "Search for devices on the network",
  default off.  It only saves the choice; the search is not built in yet.

0.1.3  (12 Dec 2026)
- ABOUT: CHECK FOR UPDATE now looks on GitHub for a newer version
  (the GitHub address was not set before).

0.1.2  (11 Dec 2026)
- On-board LED: 5 s on, 30 s off, repeated forever while running (was a
  600 ms blink).  Each switch-on is counted and printed on the serial
  port ("LED on  - switched on N times").  Setup hotspot and BOOT button
  still blink the LED as before.

0.1.1  (11 Dec 2026)
- Fixed a flood of "esp_task_wdt_reset: task not found" messages on the
  serial port while something talks to the board (web server library
  watchdog switched off: CONFIG_ASYNC_TCP_USE_WDT=0).

0.1.0  (11 Dec 2026)  - first version
- New project from the project standard (RainGauge 1.13.0 with the rain
  parts taken out), for a bare ESP32 DevKit.
- Standard start-up: saved WiFi networks, strongest access point, setup
  hotspot HouseAlarmESP-Setup, BOOT button 10 s = hotspot / 30 s = factory
  reset, gateway keepalive ping, nightly reboot, every reboot logged.
- Pages: HOME, REPORTS (General Log), SETTINGS, FILES, NTFY, ABOUT,
  remote login.  Firmware update from GitHub on ABOUT.
- Demo: Test Input on GPIO 4 (logged, NTFY alert), Test Output on GPIO 18
  (TOGGLE button on HOME).
)TXT";

// Called once from setup() after the file system is up.
void SetupVersionHistory(){
	String head = PROJECT_NAME " - VERSION HISTORY   (installed: " FW_VERSION ")";
	size_t want = head.length() + 1 + strlen_P(VERSION_HISTORY);
	File fr = SPIFFS.open(VH_FILE, "r");
	if (fr){
		size_t have = fr.size();
		String first = fr.readStringUntil('\n');
		fr.close();
		first.trim();
		if (first == head && have == want) return; // already this exact list
	}
	File fw = SPIFFS.open(VH_FILE, "w");
	if (!fw) return;
	fw.print(head);
	fw.print("\n");
	fw.print(FPSTR(VERSION_HISTORY));
	fw.close();
}
