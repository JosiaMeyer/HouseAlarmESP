// =============================================================================
// 05_ThisSystem.cpp — I/O Setup, Input Debounce & HTTP Routes
// =============================================================================

#include <Arduino.h>
#include "all_includes.h"

// -----------------------------------------------------------------------------
// SetupSystemIOs
// Initialises every board I/O per the pin map in 05_ThisSystem.h:
//   Test Output : OUTPUT, OFF at boot
//   Test Input  : INPUT_PULLUP (OPEN = HIGH, CLOSED to GND = LOW)
//   Alarm Switch: OUTPUT, LOW at boot;  Alarm Status (GPIO 34): INPUT, the
//   pins 34-39 have no internal pull-up (external resistor)
//   BOOT button : INPUT_PULLUP (05_WiFi.cpp)
// -----------------------------------------------------------------------------
void SetupSystemIOs()
{
	for (int i = 0; i < OutPorts; i++){
		OutPort[i].OUTStat = false;
		pinMode(OutPort[i].Port, OUTPUT);
		digitalWrite(OutPort[i].Port, LOW);
	}

	for (int i = 0; i < InputPorts; i++){
		pinMode(InPort[i].PinIO, InPort[i].PinIO >= 34 ? INPUT : INPUT_PULLUP);   // 34-39: no pull-up inside
		InPort[i].Input = digitalRead(InPort[i].PinIO);   // start from the real level: no change logged at boot
	}

	pinMode(IPIN_WIFI_RESET, INPUT_PULLUP);   // BOOT button (05_WiFi.cpp)
}

// -----------------------------------------------------------------------------
// Test Output (demo) — GPIO 18, HIGH = ON.
// -----------------------------------------------------------------------------
void SetTestOutput(bool on){
	digitalWrite(OPIN_TEST_OUT, on ? HIGH : LOW);
	OutPort[OIDX_TEST_OUT].OUTStat = on;
}

bool GetTestOutput(){
	return OutPort[OIDX_TEST_OUT].OUTStat;
}

// Settings that act on the I/O (after boot and after SETTINGS UPDATE).
void ApplyIoSettings(){
	if (Params) DebounceSteadyMs = constrain(Params->DebounceMs, 5, 2000);
}

void PinDebounce() {
    unsigned long now = millis();
    for (int i = 0; i < InputPorts; i++) {
        bool reading = digitalRead(InPort[i].PinIO);

        if (reading && !InPort[i].Input) {
            InPort[i].MemoryL = false;
            if (!InPort[i].MemoryH) {
                InPort[i].Time = now;
                InPort[i].MemoryH = true;
            } else if ((now - InPort[i].Time) >= (unsigned long)DebounceSteadyMs) {
                InPort[i].Input = true;
            }
        } else if (!reading && InPort[i].Input) {
            InPort[i].MemoryH = false;
            if (!InPort[i].MemoryL) {
                InPort[i].Time = now;
                InPort[i].MemoryL = true;
            } else if ((now - InPort[i].Time) >= (unsigned long)DebounceSteadyMs) {
                InPort[i].Input = false;
            }
        } else {
            InPort[i].MemoryH = InPort[i].MemoryL = false;
        }
    }
}

// -----------------------------------------------------------------------------
// MaintainDemoIO  (called every 10 ms from loop(), after PinDebounce)
// The demo: a change of the debounced Test Input is counted, logged and (if
// ticked on NTFY) sent to the phone.  The HOME button toggles the Test Output
// (the WebSocket handler only raises TestOutToggleRequested).
// Replace this with the project's own logic.
// -----------------------------------------------------------------------------
void MaintainDemoIO(){
	static bool last = InPort[IIDX_TEST_IN].Input;
	bool now = InPort[IIDX_TEST_IN].Input;
	if (now != last){
		last = now;
		TestInputChanges++;
		String m = String("Test Input ") + (now ? "OPEN" : "CLOSED");
		SaveGenReport{m};
		if (NtfyData && NtfyData->EnableInputNotify) MessageNTFY(Params->SysName + " - " + m);
	}

	if (TestOutToggleRequested){
		TestOutToggleRequested = false;
		SetTestOutput(!GetTestOutput());
		SaveGenReport(String("Test Output switched ") + (GetTestOutput() ? "ON" : "OFF") + " from HOME");
	}
}

// -----------------------------------------------------------------------------
// MaintainWebPageValues  (called every 50 ms from MaintainWebPage)
// -----------------------------------------------------------------------------
void MaintainWebPageValues(){
	SendSettingsPageValues();
	if (MainPageObject)  SendHomePageValues();
	SendAlarmPageValues();                       // 09_Alarm.cpp
	if (NtfyPageObject)  SendNtfyPageValues();   // 13_Ntfy.cpp
	SendFwValues();                              // ABOUT firmware update status (22_Update.cpp)
}

// -----------------------------------------------------------------------------
// AddRoutes
// Registers all HTTP GET/POST route handlers with the AsyncWebServer.
// -----------------------------------------------------------------------------
void AddRoutes(){
	// Remote access (23_Access.cpp): AccessOpen = everybody (sets the menu for
	// outside visitors), AccessGuard = home network or logged in, else
	// redirected to LOGIN / 403.
	AccessLoad();

	// ── Open to everybody ─────────────────────────────────────────────────────
	server.on("/",             AccessOpen(handleRoot));           // Home page          (08_Home.cpp)
	server.on("/wss.js",       handleWssJs);                      // Cached client script (04_WebPages.cpp)
	server.on("/theme.js",     handleThemeJs);                    // Dark mode / themes (04_Theme.h)
	server.on("/sethelp.js",   handleSetHelpJs);                  // SETTINGS "?" help
	server.on("/fileshelp.js", handleFilesHelpJs);                // FILES "?" help
	server.on("/login",        handleLogin);                      // LOGIN (outside visitors)  (23_Access.cpp)
	server.on("/logout",       handleLogout);
	server.on("/setpass", HTTP_POST, handleSetPass);              // SETTINGS password — home network only

	// ── Home network or logged in ─────────────────────────────────────────────
	server.on("/settings", AccessGuard(handleSettings));  // System settings  (12_Settings.cpp)
	server.on("/alarm",    AccessGuard(handleAlarm));     // ALARM page       (09_Alarm.cpp)
	server.on("/reports",  AccessGuard(handleReports));   // REPORTS: General Log — has SSIDs / IPs (10_Reports.cpp)
	server.on("/ntfy",     AccessGuard(handleNtfy));      // NTFY push        (13_Ntfy.cpp)
	server.on("/testntfy", AccessGuard(handleTestNtfy));  // Send test NTFY   (13_Ntfy.cpp)
	server.on("/api/sysinfo", AccessGuard(handleApiSysInfo)); // Heap + tasks, plain text, no 503 guard (15_About.cpp)
	server.on("/api/iplist",  HTTP_GET,  AccessGuard(handleIpList));    // NETWORK: devices table  (11_NetScan.cpp)
	server.on("/api/ipnotes", HTTP_POST, AccessGuard(handleIpNotes));   // NETWORK: SAVE User input
	server.on("/network",  AccessGuard(handleNetwork));   // NETWORK page     (11_Network.cpp)
	server.on("/about",    AccessGuard(handleAbout));     // About / OTA      (15_About.cpp)
	server.on("/startfresh", HTTP_POST, AccessGuard(handleStartFresh));  // SETTINGS "START FRESH" (12_Settings.cpp)
	server.on("/wifinet/add",    HTTP_POST, AccessGuard(handleWifiNetAdd));    // SETTINGS "WiFi Networks" (05_WiFi.cpp)
	server.on("/wifinet/delete", HTTP_POST, AccessGuard(handleWifiNetDelete));
	server.on("/wifiscan",       HTTP_GET,  AccessGuard(handleWifiScan));      // SETTINGS "Networks in range" (05_WiFi.cpp)
	server.on("/fwcheck",    HTTP_POST, AccessGuard(handleFwCheck));          // ABOUT "CHECK FOR UPDATE" (22_Update.cpp)
	server.on("/fwinstall",  HTTP_POST, AccessGuard(handleFwInstall));        // ABOUT "INSTALL FROM GITHUB"
	server.on("/fwrollback", HTTP_POST, AccessGuard(handleFwRollback));       // ABOUT "GO BACK TO <previous version>"

	// ── File Manager ──────────────────────────────────────────────────────────
	server.on("/files/view",   AccessGuard(handleFileView));
	server.on("/files/delete", AccessGuard(handleFileDeleteJson));
	server.on("/api/files",    AccessGuard(handleApiFiles));
	server.on("/files",        AccessGuard(FilesPage));
	server.on("/download",     AccessGuard(File_Download));
	server.on("/fupload", HTTP_POST,
		AccessGuard([](AsyncWebServerRequest *request){ request->redirect("/files"); }),
		AccessGuardUpload(handleFileUpload)
	);
}
