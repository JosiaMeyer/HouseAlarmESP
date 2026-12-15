// =============================================================================
// 09_Alarm.cpp — Alarm Page
// =============================================================================
// ALARM (main row, between HOME and REPORTS).  Heading ALARM, then the same
// table as HOME:
//   DESCRIPTIONS | INSTANT VALUES
//   Alarm Status          ARMED / DISARMED   follows GPIO 5 (closed = ARMED)
//   Switch Alarm On/Off   ON / OFF           + button TOGGLE ALARM ON/OFF (as on HOME)
// Alarm Status changes are written to the General Log (not to NTFY).
// TOGGLE gives a pulse on GPIO 19: HIGH (line green, ON) for ALARM_TOGGLE_MS
// (05_ThisSystem.h), then LOW (grey, OFF).  A press during a pulse is ignored.
// =============================================================================

#include <Arduino.h>
#include "all_includes.h"

#define ALARM_STATUS     0
#define ALARM_SWITCH     1
#define PAGE_VAR_ALARM   2
#define ID_ALARM       300    // Alarm page — variables (300+)

static PageVar* AlarmList        = nullptr;
static String   AlarmStatus      = "-";
static String   AlarmStatusStyle = ATT_GREY;
static String   AlarmSwitch      = "OFF";
static String   AlarmSwitchStyle = ATT_GREY;

static bool          AlarmPulse            = false;   // GPIO 19 HIGH now
static uint32_t      AlarmPulseStart       = 0;
static volatile bool AlarmToggleRequested  = false;   // WebSocket (async_tcp) -> loop()

// WebSocket {"ALARM":"toggle"} from the button (04_WebPages.cpp).
void RequestAlarmToggle(){ AlarmToggleRequested = true; }

// Debounced GPIO 5 (internal pull-up): LOW = contact closed = ARMED.
static bool alarmArmed(){ return !InPort[IIDX_ALARM_STATUS].Input; }

// Called every 10 ms from loop(), after PinDebounce().
void MaintainAlarm(){
	static bool last = alarmArmed();          // level at start: no log line at boot
	bool armed = alarmArmed();
	if (armed != last){
		last = armed;
		SaveGenReport(String("Alarm Status ") + (armed ? "ARMED" : "DISARMED"));
	}

	if (AlarmToggleRequested){
		AlarmToggleRequested = false;
		if (!AlarmPulse){
			AlarmPulse      = true;
			AlarmPulseStart = millis();
			digitalWrite(OPIN_ALARM_SWITCH, HIGH);
			OutPort[OIDX_ALARM_SWITCH].OUTStat = true;
			SaveGenReport("Switch Alarm On/Off pressed on ALARM (" + String(ALARM_TOGGLE_MS) + " ms pulse)");
		}
	}
	if (AlarmPulse && millis() - AlarmPulseStart >= ALARM_TOGGLE_MS){
		AlarmPulse = false;
		digitalWrite(OPIN_ALARM_SWITCH, LOW);
		OutPort[OIDX_ALARM_SWITCH].OUTStat = false;
	}
}

static void updateAlarmValues(){
	bool armed       = alarmArmed();
	AlarmStatus      = armed ? "ARMED" : "DISARMED";
	AlarmStatusStyle = armed ? ATT_GREEN : ATT_GREY;
	AlarmSwitch      = AlarmPulse ? "ON" : "OFF";
	AlarmSwitchStyle = AlarmPulse ? ATT_GREEN : ATT_GREY;
}

// Called every 50 ms from MaintainWebPageValues(): pushes what changed.
void SendAlarmPageValues(){
	if (!AlarmList) return;
	updateAlarmValues();
	for (int i = 0; i < PAGE_VAR_ALARM; i++){
		if (AlarmList[i].Var->HasChanged()){
			webParamUpdate(AlarmList[i].Var->GetName(), AlarmList[i].Var->GetID("V"), AlarmList[i].Var->GetVarStyle());
			AlarmList[i].Var->UpdateLast();
		}
	}
}

// -----------------------------------------------------------------------------
// MapAlarmPage  — allocates AlarmList[].  Called from InitFileSystem().
// -----------------------------------------------------------------------------
void MapAlarmPage(){
	AlarmList = new PageVar[PAGE_VAR_ALARM];
	AlarmList[ALARM_STATUS].Var = new PageElement(&AlarmStatus, F("Alarm Status"),        "", &AlarmStatusStyle, ALARM_STATUS + ID_ALARM);
	AlarmList[ALARM_SWITCH].Var = new PageElement(&AlarmSwitch, F("Switch Alarm On/Off"), "", &AlarmSwitchStyle, ALARM_SWITCH + ID_ALARM);
}

// -----------------------------------------------------------------------------
// handleAlarm  (GET /alarm)
// -----------------------------------------------------------------------------
void handleAlarm(AsyncWebServerRequest *request){
	if (!beginHtmlStream(request)) return;
	updateAlarmValues();
	resetPageBuf();
	WT_StartPage();
	WT_StartTable("DESCRIPTIONS", "INSTANT VALUES", "");   // as on HOME
	if (AlarmList)
		for (int i = 0; i < PAGE_VAR_ALARM; i++) WT_DisplayRow(&AlarmList[i]);
	WT_EndPageClass("info");
	resetHtmlBuf();
	appendHtmlStr(webHeadPage);
	append_FileAction(FA_MESS_06);
	appendMainPageSel(PS_ALARM);
	appendHtmlStr(webScriptTag);
	// Heading above the table: a WT_SectionTitle would land under the
	// DESCRIPTIONS / INSTANT VALUES row (the table puts that row first).
	// Same look as the NETWORK heading.
	appendHtmlStr("<div style='font-weight:800;letter-spacing:2px;color:#0284c7;font-size:15px;"
	              "text-align:center;padding:14px 6px 4px'>ALARM</div>");
	appendHtmlBuf(PageBuf, getPageBufLen());
	// <button>, not <input>: UpdatePage() would send it (as on HOME).
	appendHtmlStr("<div class='btns'><button class='btn btn-bl' onclick='AlarmToggle()'>TOGGLE ALARM ON/OFF</button></div>");
	appendHtmlStr(webHTMLEnd);
	sendHtmlPage(request);
}
