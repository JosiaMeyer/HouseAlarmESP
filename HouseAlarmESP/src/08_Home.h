#pragma once

// =============================================================================
// 08_Home.h — Home Page Globals & Display Constants
// =============================================================================

// ─── Home Page Row Index Constants ───────────────────────────────────────────
// Live values pushed over the WebSocket whenever they change.
// (Network + signal are on NETWORK.)  The demo rows show a bare DevKit working;
// replace them with the project's own values.
	#define HOME_TEST_IN       0   // demo Test Input (GPIO 4): OPEN / CLOSED
	#define HOME_TEST_CHANGES  1   // debounced input changes since boot
	#define HOME_TEST_OUT      2   // demo Test Output (GPIO 18): ON / OFF
	#define HOME_UPTIME        3   // time since the last restart

	#define PAGE_VAR_HOME      4   // Total number of home page PageVar entries

	inline bool     HomePageReady = false;
	inline PageVar* HomeList      = nullptr;
	inline int      InternetSec   = 0;   // Current seconds value from SNTP (updated by CompileDateTime)

// ─── Home page live values (bound to HomeList[] PageElements) ───────────────
	inline String HomeTestIn       = "";
	inline String HomeTestInStyle  = "color: black; font-size:14px";
	inline int    HomeTestChanges  = 0;
	inline String HomeTestOut      = "";
	inline String HomeTestOutStyle = "color: black; font-size:14px";
	inline String HomeUptime       = "";
	inline String HomeStyle        = "color: black; font-size:14px";

// ─── Background Colour Attribute Strings ─────────────────────────────────────
	#define ATT_RED    "color:white;background-color:red;padding:4px 10px;border-radius:6px"
	#define ATT_WHITE  "color:black;background-color:white"
	#define ATT_ORANGE "color:black;background-color:orange;padding:4px 10px;border-radius:6px"
	#define ATT_YELLOW "color:black;background-color:yellow;padding:4px 10px;border-radius:6px"
	#define ATT_GREEN  "color:white;background-color:green;padding:4px 10px;border-radius:6px"
	#define ATT_GREY   "color:white;background-color:#64748b;padding:4px 10px;border-radius:6px"
