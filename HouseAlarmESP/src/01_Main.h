#pragma once

// =============================================================================
// PROJECT IDENTITY  (STANDARD.md C1) — the only place this project names itself.
// A new project from this template changes only this block (+ the pin map in
// 05_ThisSystem.h and its own modules).
// =============================================================================
#define FW_VERSION        "0.1.2"                  // bump with every change you upload (+ 24_VersionHistory.cpp)
#define PROJECT_NAME      "HouseAlarmESP"
#define PROJECT_DESC      "ESP32 DevKit test bench (project standard template)"
#define PROJECT_PCB       "none (bare ESP32 DevKit)"
#define PROJECT_BOARD     "ESP32 DevKit (ESP32-WROOM-32, 4 MB, no PSRAM)"
#define PROJECT_HOSTNAME  "housealarmesp"           // mDNS: http://housealarmesp.local/ — own name per device (5.1)
#define PROJECT_SETUP_AP  "HouseAlarmESP-Setup"     // setup hotspot (open, 192.168.4.1)
#define FW_UPDATE_URL     ""                       // GitHub Pages of the public repo, e.g. "https://<name>.github.io/HouseAlarmESP/" — "" = not set yet
#define FW_BIN_DEFAULT    "firmware/housealarmesp.bin"   // when version.json names no "bin"
#define FW_MARKER         "#HOUSEALARMESP-ESP32-FIRMWARE" // must be in every .bin of this project ('#' once)
#define FW_CHIP_ID        0                        // ESP image header chip id: 0 = ESP32, 2 = ESP32-S2, 9 = ESP32-S3
#define FW_CHIP_NAME      "ESP32"

// =============================================================================
// 01_Main.h — Global Definitions, System Libraries & Core State Variables
// =============================================================================

// ─── Runtime Object Presence Flags ───────────────────────────────────────────
	inline bool MainPageObject       = false;  // Home page PageVar list allocated

// ─── Board Revision ──────────────────────────────────────────────────────────
	#define BRD_VERSION 1

// ─── Debug / Production Switch ───────────────────────────────────────────────
// Set DEBUG 1 for development (Serial output enabled).
// Set DEBUG 0 for production  (all DEBUG_PRINT* calls compile to nothing).
	#define DEBUG 1

	// `if (Serial)` keeps a board with native USB (S2 / S3: USBCDC) from
	// blocking when no terminal is attached.  On the ESP32 DevKit Serial is a
	// UART (USB bridge chip) and always true — the gate costs nothing there.
	#if DEBUG
		#define DEBUG_PRINT(x)          do { if (Serial) Serial.print(x);   } while (0)
		#define DEBUG_PRINTLN(x)        do { if (Serial) Serial.println(x); } while (0)
		#define DEBUG_PRINTF(x, ...)    do { if (Serial) Serial.printf(x, ##__VA_ARGS__); } while (0)
	#else
		#define DEBUG_PRINT(x)
		#define DEBUG_PRINTLN(x)
		#define DEBUG_PRINTF(x, ...)
	#endif

// ─── Third-Party Library Includes ────────────────────────────────────────────
	#include <WiFi.h>
	#include <WiFiUdp.h>
	#include <SPIFFS.h>
	#include <ESPAsyncWebServer.h>
	#include <ArduinoJson.h>
	#include <Ticker.h>

// ─── Board-Specific Pin Aliases ──────────────────────────────────────────────
	#if defined(ARDUINO_ARCH_ESP32)
		// ESP32 DevKit on-board blue LED (GPIO 2), active HIGH.  Used as the
		// heartbeat: 5 s on / 30 s off = running (MaintainLedCycle, every
		// switch-on counted on the serial port), fast flicker = searching for /
		// joining a WiFi network, fast blink = setup hotspot.
		#define LEDOUT   2
	#endif

	inline bool HeartbeatState = false;   // current heartbeat LED on/off state

// ─── Heap Monitor Thresholds ─────────────────────────────────────────────────
	#define MIN_FREE_HEAP    10000
	#define HEAP_FREE_MIN    18000
	#define REFUSE_REBOOT_MS 30000UL   // reboot when pages are refused (503 "Low memory") for 30 s in a row (1.12.0)
	#define REFUSE_GAP_MS     5000UL   // no refusal for 5 s = the streak is over
	inline volatile uint32_t Refuse503FirstMs = 0;   // start of the current refusal streak (0 = none) — set in async_tcp
	inline volatile uint32_t Refuse503LastMs  = 0;   // last refusal
	#define HEAP_MAXBLK_MIN  10000   // a page needs its snapshot (up to HTML_BUF_SIZE in DRAM without PSRAM) + send buffer

// ─── Gateway Reachability Guard (MaintainGatewayWatch, 01_Main.cpp) ─────────
// WiFi.status() alone can keep reporting WL_CONNECTED while the device has
// silently dropped off the network (no ping, no ARP reply). Pinging the
// router proves the link actually carries traffic; reboot if it goes silent.
// The ping ALSO acts as a keepalive so the AP/router doesn't age this client out.
	#define GW_PING_INTERVAL_MS   15000UL    // One ping to the gateway every 15 s
	#define GW_PING_TIMEOUT_MS     2000UL    // Per-ping reply timeout
	#define GW_UNREACHABLE_MS     60000UL    // Reboot after 1 min with no reply (was 5 min until 1.12.0)

// ─── Watchdog Variables ───────────────────────────────────────────────────────
	inline Ticker secondTick;
	inline volatile int watchdogCount = 0;
	inline String localIP;
	inline long int cycles = 0;
