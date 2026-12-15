// =============================================================================
// main.cpp — Boot Sequence & Cooperative Main Loop
// =============================================================================
//
// Project   : HouseAlarmESP — ESP32 DevKit test bench, built to the project
//             standard (_STANDARD/STANDARD.md): RainGauge 1.13.0 with the
//             rain parts taken out, plus a small input / output demo.
// Platform  : ESP32 DevKit (ESP32-WROOM-32, dual-core LX6, 240 MHz,
//             4 MB Flash, no PSRAM, 520 KB SRAM)
// Framework : Arduino  (PlatformIO, pioarduino arduino-esp32 3.x)
// PCB       : none (bare DevKit)
//
// Skeleton from KamerHeadboard/Headboard via RainGauge — everything runs in
// loop() on millis() timers instead of FreeRTOS tasks (STANDARD.md A12).
//
// loop() schedule:
//   every  10 ms : LEDToggle, MaintainGatewayWatch, MaintainTimers, PinDebounce,
//                  MaintainDemoIO, MaintainNtfy, MaintainWsCommands,
//                  MaintainScheduledReboot, MaintainHeapGuard,
//                  MaintainWifiResetButton
//
// No application tasks: code that runs in async_tcp / esp_timer only queues
// or flags work for loop() — see CLAUDE.md "Everything runs in loop()".
//   every  50 ms : MaintainWebPage           (inside MaintainWebService)
//   every 200 ms : ArduinoOTA.handle         (inside MaintainWebService)
//   every 500 ms : MaintainHomePage                       (inside MaintainWebService)
//   every pass   : UpdateWebPageTime (self-limits to 1/s), feed watchdog, delay(1)
// =============================================================================

#include <Arduino.h>
#include "all_includes.h"

// Main loop() runs all maintenance.  8 KB (the Arduino default); RainGauge
// used ~2.5 KB (ABOUT page: "loopTask ... stack free (min)").
// If that free figure ever drops below ~2 KB, raise it.
SET_LOOP_TASK_STACK_SIZE(8192);

static uint32_t lastPrint = 0;
String PrevMessage = "";
String FSInitLog   = "";

void setup(){
	Serial.begin(115200);
	// Every Serial write is gated on `if (Serial)` (DEBUG_* in 01_Main.h).  On the
	// DevKit Serial is a UART behind a USB bridge chip: it never blocks on a
	// missing terminal, so no TX timeout is needed (that is for native USB, S2 / S3).
	#if DEBUG
		// Give a serial monitor time to attach so it catches the boot log — but
		// only actually wait while none is connected.
		delay(1500);
	#endif

	// --- Boot banner (best-effort; skipped when no USB host is attached) ---
	if (Serial) {
		Serial.println();
		Serial.println(F("======================================================"));
		Serial.printf ("  " PROJECT_NAME "  %s  |  build %s %s\n", FW_VERSION, __DATE__, __TIME__);
		Serial.printf ("  reset reason : %d\n", (int) esp_reset_reason());
		Serial.printf ("  free heap    : %u bytes\n", ESP.getFreeHeap());
		Serial.printf ("  PSRAM        : %u bytes\n", ESP.getPsramSize());
		Serial.println(F("======================================================"));
	}

	InitHardware();

	InitFileSystem();

	DEBUG_PRINTLN(F("\nBootUp " PROJECT_NAME "  (hardware + filesystem init done)"));

	if (FSInitLog.length() > 0) DEBUG_PRINT(FSInitLog);

	// Join the saved default hotspot, or scan for a known one (05_WiFi.cpp);
	// reboot if every attempt fails.
	if (!SetupWiFi()) {
		SaveGenReport F("REBOOT - WiFi connect failed");
		DEBUG_PRINTLN(F("\n*** WiFi connect FAILED - restarting in 2s ***\n"));
		delay(2000);
		ESP.restart();
	}
	else {

		DEBUG_PRINTLN(F("*** WiFi connected ***"));
		SetupTime();
		SetupAbout();
		SetupVersionHistory();     // /VersionHistory.txt for FILES (24_VersionHistory.cpp)
		SetupNetScan();            // /IPAddresslist.txt (11_NetScan.cpp)
		SetupOTA();
		SetupWebPage();
		UpdateTimerTimes();

		SaveGenReport("- Up and Running after Reboot  (" + WiFi.SSID() + "  " +
		              WiFi.localIP().toString() + ", heap " + String(ESP.getFreeHeap()) + ")");
		LogWatchdogReboot();       // "REBOOT - Watchdog" if that caused this boot (01_Main.cpp)

		localIP = WiFi.localIP().toString();

		WatchdogSetup();
		activateTimer(TIM_STABILIZE_DELAY);

		DEBUG_PRINTLN("Setup complete — entering main loop");
	}
}

void loop(){
	// During an OTA flash, do nothing but pump the update stream as fast as
	// possible — anything else can stall or kill the transfer.
	if (OTAInProgress){
		ArduinoOTA.handle();
		delay(1);
		return;
	}

	const uint32_t now = millis();
	watchdogCount = 0;                 // feed the software watchdog (01_Main.cpp)

	static uint32_t t10 = 0;
	if (now - t10 >= 10){
		t10 = now;
		LEDToggle();                   // LED heartbeat, WiFi-loss reboot
		MaintainGatewayWatch();        // KEEPALIVE ping + reboot if the router stops answering for 1 min — do NOT remove
		MaintainTimers();              // expire elapsed software timers
		MaintainWifiResetButton();     // "0" button: 10 s WiFi setup hotspot, 30 s factory reset
		PinDebounce();                 // debounce the inputs (05_ThisSystem.cpp)
		MaintainDemoIO();              // demo: Test Input changes + HOME output toggle
		MaintainAlarm();               // ALARM page: status inputs + toggle pulses
		MaintainNtfy();                // send queued NTFY messages (AsyncClient, never blocks)
		MaintainWsCommands();          // apply WebSocket commands queued by async_tcp
		MaintainStartFresh();          // SETTINGS "START FRESH" — wipe data files + restart (flag from async_tcp)
		MaintainAccess();              // remote access password save + login log lines (23_Access.cpp)
		MaintainWifiNets();            // SETTINGS "WiFi Networks" add / delete (queued by async_tcp)
		MaintainNetScan();             // search for devices on the network: at switch-on + every night (own task)
		MaintainFwUpdate();            // ABOUT firmware CHECK / INSTALL from GitHub (blocking, by hand) + restart after upload
		MaintainScheduledReboot();     // scheduled daily reboot
		MaintainHeapGuard();           // low-heap / fragmentation self-reboot
	}

	MaintainWebService();             // ArduinoOTA + web/WebSocket upkeep (self-timed)

	delay(1);                          // yield to AsyncTCP / WiFi / IDLE task
}

void PrintTestMsg(String Message, uint32_t seconds){
	if (Message != PrevMessage) {
		PrevMessage = Message;
		lastPrint   = millis();
		DEBUG_PRINTLN(Message);
	} else if (millis() - lastPrint >= seconds * 1000UL) {
		lastPrint = millis();
		DEBUG_PRINTLN(Message);
	}
}
