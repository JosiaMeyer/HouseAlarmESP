// =============================================================================
// 09_Alarm.cpp — Alarm Page
// =============================================================================
// ALARM (main row, between HOME and REPORTS).  Heading ALARM, then the same
// table as HOME:
//   DESCRIPTIONS | INSTANT VALUES
//   Alarm Status           ARMED / DISARMED   input  GPIO 5  (closed = ARMED)
//   Switch Alarm On/Off    ON / OFF           output GPIO 19 (pulse)
//   Outdoor Alarm Status   ARMED / DISARMED   input  GPIO 17 (closed = ARMED)
//   Outdoor Alarm On/Off   ON / OFF           output GPIO 23 (pulse)
//   Olarm On/Off           ON / OFF           output GPIO 25 (stays on / off)
// + buttons TOGGLE ALARM ON/OFF, TOGGLE OUTDOOR ALARM ON/OFF, TOGGLE OLARM ON/OFF.
//
// Status inputs: changes are written to the General Log (not to NTFY).
// Toggle outputs: a press gives a HIGH pulse (line green, ON) for
// ALARM_TOGGLE_MS / OUTDOOR_TOGGLE_MS (05_ThisSystem.h), then LOW (grey, OFF).
// A press during a pulse is ignored.  Olarm On/Off (pulseMs 0) flips at each
// press and stays (OFF after a restart).  Pins: 05_ThisSystem.h.
// =============================================================================

#include <Arduino.h>
#include "all_includes.h"

#define ID_ALARM       300    // Alarm page — variables (300+)

// ─── Status inputs (debounced, internal pull-up: LOW = closed = ARMED) ───────
struct AlarmInput {
	int         idx;              // InPort[] index
	const char* name;             // row text and log text
	String      value = "-";
	String      style = ATT_GREY;
	bool        last  = false;
};

// ─── Toggle outputs (HIGH pulse) ─────────────────────────────────────────────
struct AlarmOutput {
	int           idx;            // OutPort[] index
	const char*   name;           // row text and log text
	uint32_t      pulseMs;        // 0 = stays on / off (flips at each press)
	String        value = "OFF";
	String        style = ATT_GREY;
	bool          pulse = false;  // pin HIGH now (pulse running, or latched ON)
	uint32_t      start = 0;
	volatile bool request = false;   // WebSocket (async_tcp) -> loop()
};

static AlarmInput  alarmIn[]  = { { IIDX_ALARM_STATUS,   "Alarm Status"         },
                                  { IIDX_OUTDOOR_STATUS, "Outdoor Alarm Status" } };
static AlarmOutput alarmOut[] = { { OIDX_ALARM_SWITCH,   "Switch Alarm On/Off",  ALARM_TOGGLE_MS   },
                                  { OIDX_OUTDOOR_SWITCH, "Outdoor Alarm On/Off", OUTDOOR_TOGGLE_MS },
                                  { OIDX_OLARM_SWITCH,   "Olarm On/Off",         0 } };
#define ALARM_INS   (int)(sizeof(alarmIn)  / sizeof(alarmIn[0]))
#define ALARM_OUTS  (int)(sizeof(alarmOut) / sizeof(alarmOut[0]))

// Rows on the page, top to bottom.
#define PAGE_VAR_ALARM 5
static PageVar* AlarmList = nullptr;

static bool inArmed(const AlarmInput& in){ return !InPort[in.idx].Input; }

// WebSocket {"ALARM":"toggle"} / {"OUTDOOR":"toggle"} from the buttons (04_WebPages.cpp).
void RequestAlarmToggle() { alarmOut[0].request = true; }
void RequestOutdoorToggle(){ alarmOut[1].request = true; }
void RequestOlarmToggle() { alarmOut[2].request = true; }

// Called every 10 ms from loop(), after PinDebounce().
void MaintainAlarm(){
	static bool started = false;
	if (!started){                                       // level at start: no log line at boot
		started = true;
		for (int i = 0; i < ALARM_INS; i++) alarmIn[i].last = inArmed(alarmIn[i]);
	}
	for (int i = 0; i < ALARM_INS; i++){
		AlarmInput& in = alarmIn[i];
		bool armed = inArmed(in);
		if (armed != in.last){
			in.last = armed;
			SaveGenReport(String(in.name) + (armed ? " ARMED" : " DISARMED"));
		}
	}
	for (int i = 0; i < ALARM_OUTS; i++){
		AlarmOutput& o = alarmOut[i];
		int pin = OutPort[o.idx].Port;
		if (o.request && o.pulseMs == 0){             // stays on / off
			o.request = false;
			o.pulse = !o.pulse;
			digitalWrite(pin, o.pulse ? HIGH : LOW);
			OutPort[o.idx].OUTStat = o.pulse;
			SaveGenReport(String(o.name) + " switched " + (o.pulse ? "ON" : "OFF") + " from ALARM");
		}
		if (o.request){
			o.request = false;
			if (!o.pulse){
				o.pulse = true;
				o.start = millis();
				digitalWrite(pin, HIGH);
				OutPort[o.idx].OUTStat = true;
				SaveGenReport(String(o.name) + " pressed on ALARM (" + String(o.pulseMs) + " ms pulse)");
			}
		}
		if (o.pulse && o.pulseMs && millis() - o.start >= o.pulseMs){
			o.pulse = false;
			digitalWrite(pin, LOW);
			OutPort[o.idx].OUTStat = false;
		}
	}
}

static void updateAlarmValues(){
	for (int i = 0; i < ALARM_INS; i++){
		bool armed = inArmed(alarmIn[i]);
		alarmIn[i].value = armed ? "ARMED" : "DISARMED";
		alarmIn[i].style = armed ? ATT_GREEN : ATT_GREY;
	}
	for (int i = 0; i < ALARM_OUTS; i++){
		alarmOut[i].value = alarmOut[i].pulse ? "ON" : "OFF";
		alarmOut[i].style = alarmOut[i].pulse ? ATT_GREEN : ATT_GREY;
	}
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
// Row order: Alarm Status, Switch Alarm On/Off, Outdoor Alarm Status,
// Outdoor Alarm On/Off, Olarm On/Off.
// -----------------------------------------------------------------------------
// Row text: name, Input/Output and the GPIO pin in brackets,
// e.g. "Alarm Status (Input GPIO 5)", "Olarm On/Off (Output GPIO 25)".
// The pin comes from InPort[] / OutPort[], so it follows 05_ThisSystem.h.
static String inLabel (const AlarmInput&  in){ return String(in.name) + " (Input GPIO " + String(InPort[in.idx].PinIO) + ")"; }
static String outLabel(const AlarmOutput& o) { return String(o.name) + " (Output GPIO " + String(OutPort[o.idx].Port)  + ")"; }

void MapAlarmPage(){
	AlarmList = new PageVar[PAGE_VAR_ALARM];
	for (int k = 0; k < 2; k++){
		AlarmInput&  in = alarmIn[k];
		AlarmOutput& o  = alarmOut[k];
		AlarmList[2 * k].Var     = new PageElement(&in.value, inLabel(in), "", &in.style, ID_ALARM + 2 * k);
		AlarmList[2 * k + 1].Var = new PageElement(&o.value,  outLabel(o), "", &o.style,  ID_ALARM + 2 * k + 1);
	}
	AlarmList[4].Var = new PageElement(&alarmOut[2].value, outLabel(alarmOut[2]), "", &alarmOut[2].style, ID_ALARM + 4);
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
	appendHtmlStr("<div class='btns'><button class='btn btn-bl' onclick='AlarmToggle()'>TOGGLE ALARM ON/OFF</button>"
	              "<button class='btn btn-bl' onclick='OutdoorToggle()'>TOGGLE OUTDOOR ALARM ON/OFF</button>"
	              "<button class='btn btn-bl' onclick='OlarmToggle()'>TOGGLE OLARM ON/OFF</button></div>");
	appendHtmlStr(webHTMLEnd);
	sendHtmlPage(request);
}
