#pragma once
#include <memory>

// =============================================================================
// 12_Settings.h — System Parameters Class, Page Buffer & Settings Page Globals
// =============================================================================
// Declares the AllParams class (system name, logging flag, scheduled reboot)
// with JSON persistence, and the PageBuf / HtmlBuf used by all
// page builders to avoid heap fragmentation from String += operations.
// =============================================================================

// Default time zone (a label from TZ_OPTIONS in 02_Time.cpp): Greenwich for the
// public firmware; a private build can start on South African time with
// PRIVATE_DEFAULT_TZ_SAST in the git-ignored wifi_secrets.h.
#if __has_include("wifi_secrets.h")
	#include "wifi_secrets.h"
#endif
#ifdef PRIVATE_DEFAULT_TZ_SAST
	#define TZ_DEFAULT_LABEL "South Africa, Zimbabwe, Mozambique (SAST, UTC+2)"
#else
	#define TZ_DEFAULT_LABEL "Greenwich (GMT / UTC, no daylight saving)"
#endif

// =============================================================================
// AllParams
// Holds global system configuration that is stored in /AllParams.json.
// =============================================================================
class AllParams
{
public:
	AllParams();    // Constructor
	~AllParams();   // Destructor
	void WriteData(); // Serialise settings to /AllParams.json
	void ReadData();  // Deserialise settings from /AllParams.json

	// ── System Settings ───────────────────────────────────────────────────────
	String SysName             = "HouseAlarmESP"; // Displayed in the H01 page header
	bool   LogGeneralEvents    = true;         // Append timestamped entries to GeneralLog.txt
	bool   SearchDevices       = false;        // "Search for devices on the network" switch (saved only, no search yet)
	bool   ShowSysInfo         = false;        // ABOUT: show Memory + Tasks sections (diagnostics)
	bool   ShowOtaInfo         = false;        // ABOUT: show the PC-upload (ArduinoOTA) rows — upload works either way
	String TimeZone            = TZ_DEFAULT_LABEL; // a TZ_OPTIONS label (02_Time.cpp) — SETTINGS dropdown

	// ── Scheduled Reboot (STANDARD.md A11) ───────────────────────────────────
	bool   RebootEnable1       = true;    // Armed/disarmed
	String RebootTime1         = "00:05"; // Reboot time (HH:MM)

	// ── Demo I/O (05_ThisSystem.cpp) ─────────────────────────────────────────
	int    DebounceMs          = 50;      // Test Input must be steady this long to count
};

	inline AllParams *Params = nullptr;   // Global system parameters object

// ─── Settings Page Row Index Constants ───────────────────────────────────────
	#define SET_SYSNAME           0   // System name text input
	#define SET_LOG_GENERAL       1   // Log general events - not a table row: switch above the table

	#define PAGE_VAR_SETTINGS_BASE  1  // Rows rendered by the generic per-row loop

	#define SET_REBOOT_EN1        2   // Scheduled Reboot — enable checkbox
	#define SET_REBOOT_TIME1      3   // Scheduled Reboot — HH:MM

	#define SET_SHOW_SYSINFO      4   // ABOUT: show Memory + Tasks checkbox
	#define SET_TIME_ZONE         5   // Time zone dropdown (02_Time.cpp TZ_OPTIONS)
	#define SET_SHOW_OTA          6   // ABOUT: show PC-upload (OTA) rows checkbox
	#define SET_DEBOUNCE          7   // Demo: Test Input debounce (ms)

	#define PAGE_VAR_SETTINGS     8   // Total number of settings page PageVar entries

// =============================================================================
// Page Build Buffer  (WT_* table content only)
// (allocated in InitFileSystem(), 03_Files.cpp — PSRAM if the board has it)
// =============================================================================
	#define PAGE_BUF_SIZE 12000
	inline char   PageBufFallback[1];             // until allocated: everything is cut off, nothing written past it
	inline char*  PageBuf = PageBufFallback;
	inline size_t PageBufCap = sizeof(PageBufFallback);
	inline size_t PageBufPos = 0;

	inline void   resetPageBuf()                   { PageBufPos = 0; }
	inline void   appendToPageBuf(const char *s)   { while (*s && PageBufPos + 1 < PageBufCap) PageBuf[PageBufPos++] = *s++; }
	inline void   appendToPageBuf(const String &s) { for (size_t i = 0; i < s.length() && PageBufPos + 1 < PageBufCap; ++i) PageBuf[PageBufPos++] = s[i]; }
	inline size_t getPageBufLen()                  { PageBuf[PageBufPos] = '\0'; return PageBufPos; }

// =============================================================================
// HTML Assembly Buffer  (full page — used by every page handler)
// =============================================================================
// HtmlBuf is allocated once in InitFileSystem(): PSRAM if the board has it
// (ps_malloc), else DRAM.  The ESP32 DevKit has no PSRAM, so keep it small.
// Every page handler calls resetHtmlBuf(), fills via appendHtml*(), then
// sends with sendHtmlPage().
// =============================================================================
	inline constexpr size_t HTML_BUF_SIZE = 24000;   // REPORTS (General Log) is the largest page
	inline char*   HtmlBuf    = nullptr;   // allocated in InitFileSystem()
	inline size_t  HtmlBufPos = 0;

	inline void   resetHtmlBuf()  { HtmlBufPos = 0; if (HtmlBuf) HtmlBuf[0] = '\0'; }
	inline size_t getHtmlBufLen() { if (HtmlBuf) HtmlBuf[HtmlBufPos] = '\0'; return HtmlBufPos; }

	// Append a null-terminated C-string into HtmlBuf (memcpy — fast)
	inline void appendHtmlStr(const char *s) {
		if (!HtmlBuf) return;
		size_t n = strlen(s);
		if (HtmlBufPos + n < HTML_BUF_SIZE - 1) {
			memcpy(HtmlBuf + HtmlBufPos, s, n);
			HtmlBufPos += n;
			HtmlBuf[HtmlBufPos] = '\0';
		}
	}

	// Append exactly n bytes (for PageBuf content which has no null at position n)
	inline void appendHtmlBuf(const char *s, size_t n) {
		if (!HtmlBuf || !n) return;
		if (HtmlBufPos + n < HTML_BUF_SIZE - 1) {
			memcpy(HtmlBuf + HtmlBufPos, s, n);
			HtmlBufPos += n;
			HtmlBuf[HtmlBufPos] = '\0';
		}
	}

	inline PageVar* SettingsList;                          // PageVar array for the Settings web page
	inline String   SetStyle = "color: black; font-size:14px"; // Default label style for settings rows

// =============================================================================
// sendHtmlPage — Stream page from a snapshot (PSRAM if there is any, else DRAM).
// =============================================================================
// Copies HtmlBuf into a fresh buffer (only the page length) for this response.
// The filler callback feeds it to ESPAsyncWebServer in TCP-sized chunks with
// Content-Length set so the browser renders immediately (no chunked encoding).
// std::shared_ptr frees the snapshot when the response is delivered or
// cancelled.
// =============================================================================
	inline void sendHtmlPage(AsyncWebServerRequest *request) {
		size_t len = getHtmlBufLen();
		if (!HtmlBuf || !len) { request->send(500); return; }
		char* raw = (char*)ps_malloc(len);
		if (!raw) raw = (char*)malloc(len);
		if (!raw)  { request->send(500); return; }
		memcpy(raw, HtmlBuf, len);
		auto snap = std::shared_ptr<char>(raw, [](char* p){ free(p); });
		request->send("text/html", len,
			[snap, len](uint8_t* buf, size_t maxLen, size_t index) -> size_t {
				size_t remaining = len - index;
				if (!remaining) return 0;
				size_t n = remaining < maxLen ? remaining : maxLen;
				memcpy(buf, snap.get() + index, n);
				return n;
			}
		);
	}
