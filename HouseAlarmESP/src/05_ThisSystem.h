#pragma once

// =============================================================================
// 05_ThisSystem.h — Hardware I/O Map, Debounce Engine & Navigation Constants
// =============================================================================
// HouseAlarmESP — ESP32 DevKit (ESP32-WROOM-32), no PCB: a bare dev board.
//
// | Peripheral                 | GPIO    | Direction | Notes                         |
// | -------------------------- | ------- | --------- | ----------------------------- |
// | On-board LED (heartbeat)   | GPIO 2  | OUTPUT    | LEDOUT in 01_Main.h, HIGH = on|
// | BOOT button (on the board) | GPIO 0  | INPUT     | LOW = pressed; hold 10 s WiFi,|
// |                            |         |           | 30 s factory (05_WiFi.h)      |
// | Test Input  (demo)         | GPIO 4  | INPUT     | internal pull-up; a button or |
// |                            |         |           | wire to GND = CLOSED          |
// | Test Output (demo)         | GPIO 18 | OUTPUT    | HIGH = ON; LED + 330R to GND  |
// | Alarm Status               | GPIO 5  | INPUT     | internal pull-up; contact to  |
// |                            |         |           | GND closed = ARMED            |
// | Switch Alarm On/Off        | GPIO 19 | OUTPUT    | HIGH pulse ALARM_TOGGLE_MS    |
// |                            |         |           | when TOGGLE is pressed        |
// | Outdoor Alarm Status       | GPIO 17 | INPUT     | internal pull-up; contact to  |
// |                            |         |           | GND closed = ARMED            |
// | Outdoor Alarm On/Off       | GPIO 23 | OUTPUT    | HIGH pulse OUTDOOR_TOGGLE_MS  |
// |                            |         |           | when TOGGLE is pressed        |
// | Olarm On/Off               | GPIO 25 | OUTPUT    | HIGH = ON, flips at each      |
// |                            |         |           | TOGGLE press; OFF at boot     |
//
// GPIO 0 is a strapping pin: the firmware only reads it while running, and
// restarts only after the button is released.  Avoid 6-11 (flash), 34-39 are
// inputs only (no pull-ups), 5 / 12 / 15 are strapping pins (GPIO 5 closed at
// power-on is harmless: it only sets the SDIO timing, which is not used).
// =============================================================================

	#if defined(ARDUINO_ARCH_ESP32)

// =============================================================================
// Output Pin Numbers  (OPIN_*)
// =============================================================================
	#define OPIN_TEST_OUT   18   // demo Test Output — HIGH = ON
	#define OPIN_ALARM_SWITCH 19 // Switch Alarm On/Off — HIGH pulse (ALARM page)
	#define OPIN_OUTDOOR_SWITCH 23 // Outdoor Alarm On/Off — HIGH pulse (ALARM page)
	#define OPIN_OLARM_SWITCH 25 // Olarm On/Off — HIGH = ON, stays (ALARM page)

	// How long GPIO 19 stays HIGH (and the ALARM line green) per TOGGLE press.
	// Paradox SP6000+ momentary keyswitch zone: the key must be ON (zone open)
	// for 3 s (Installation Guide p. 28), plus the 600 ms default zone timer.
	// Change it here and build again.
	#define ALARM_TOGGLE_MS 3500
	// Same for GPIO 23 (Outdoor Alarm On/Off).
	#define OUTDOOR_TOGGLE_MS 3500

// =============================================================================
// Input Pin Numbers  (IPIN_*)
// =============================================================================
	#define IPIN_TEST_IN     4   // demo Test Input, internal pull-up — LOW = CLOSED
	#define IPIN_ALARM_STATUS 5  // Alarm Status, internal pull-up — LOW = closed = ARMED
	#define IPIN_OUTDOOR_STATUS 17 // Outdoor Alarm Status, internal pull-up — LOW = closed = ARMED
	#define IPIN_WIFI_RESET  0   // on-board BOOT button, LOW = pressed (05_WiFi.cpp)

// =============================================================================
// Output Array Index Aliases  (OIDX_*)  — index into OutPort[]
// =============================================================================
	#define OIDX_TEST_OUT    0
	#define OIDX_ALARM_SWITCH 1
	#define OIDX_OUTDOOR_SWITCH 2
	#define OIDX_OLARM_SWITCH 3

// =============================================================================
// Input Array Index Aliases  (IIDX_*)  — index into InPort[]
// =============================================================================
	#define IIDX_TEST_IN     0
	#define IIDX_ALARM_STATUS 1
	#define IIDX_OUTDOOR_STATUS 2

	#endif   // ARDUINO_ARCH_ESP32

// =============================================================================
// Input Debounce Engine
// InPort[].Input is the debounced pin level (true = HIGH = OPEN with the pull-up).
// The steady time comes from Settings (Params->DebounceMs, ApplyIoSettings()).
// =============================================================================
	inline int DebounceSteadyMs = 50;

	struct DebounceStruct
	{
		const int    PinIO;
		bool         MemoryH;
		bool         MemoryL;
		bool         Input;
		unsigned long Time;
		bool         Status;
		String       Desc;
	};

	#define InputPorts   3

	inline DebounceStruct InPort[InputPorts] =
	{
		{ IPIN_TEST_IN,      false, false, true, 0, false, "TEST INPUT" },
		{ IPIN_ALARM_STATUS, false, false, true, 0, false, "ALARM STATUS" },
		{ IPIN_OUTDOOR_STATUS, false, false, true, 0, false, "OUTDOOR ALARM STATUS" },
	};

	inline uint32_t TestInputChanges = 0;     // debounced changes since boot (HOME)
	inline volatile bool TestOutToggleRequested = false;   // HOME button (WebSocket, async_tcp -> loop)

// =============================================================================
// Output Port Structure
// =============================================================================
	struct OutPortStruct
	{
		int    Port;
		String Desc;
		bool   OUTStat;
	};

	#define OutPorts   4

	inline OutPortStruct OutPort[OutPorts] =
	{
		{ OPIN_TEST_OUT,     "TEST_OUT",     false },
		{ OPIN_ALARM_SWITCH, "ALARM_SWITCH", false },
		{ OPIN_OUTDOOR_SWITCH, "OUTDOOR_ALARM_SWITCH", false },
		{ OPIN_OLARM_SWITCH,  "OLARM_SWITCH",  false },
	};

// =============================================================================
// Navigation Page Index Constants  (PS_*)  — tab strip in appendMainPageSel()
// =============================================================================
	#define PS_HOME       1
	#define PS_SETTINGS   2
	#define PS_REPORTS    3   // REPORTS (main row): General Log, newest first
	#define PS_FILES      4
	#define PS_NTFY       5
	#define PS_ABOUT      6
	#define PS_NETWORK    7   // NETWORK (main row)
	#define PS_ALARM      8   // ALARM (main row)
	#define PS_LOGIN      9   // LOGIN tab (outside visitors, password set)
	// SETTINGS / FILES / NTFY / ABOUT sit under OTHER (second row)

// =============================================================================
// WT_* Table-Builder Type Constants
// =============================================================================
	#define WT_LABEL   0
	#define WT_INPUT   1
	#define WT_FIRST   2
	#define WT_NEXT    3
	#define WT_MORE    5
	#define WT_LAST    4
