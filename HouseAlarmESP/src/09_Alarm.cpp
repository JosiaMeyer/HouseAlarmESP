// =============================================================================
// 09_Alarm.cpp — Alarm Page
// =============================================================================
// ALARM (main row, between HOME and REPORTS).  Same table as HOME:
//   DESCRIPTIONS | INSTANT VALUES
//   Alarm Status          -
//   Switch Alarm On/Off   -
// The inputs / outputs are assigned to these rows later; until then they show "-".
// =============================================================================

#include <Arduino.h>
#include "all_includes.h"

#define ALARM_STATUS     0
#define ALARM_SWITCH     1
#define PAGE_VAR_ALARM   2
#define ID_ALARM       300    // Alarm page — variables (300+)

static PageVar* AlarmList        = nullptr;
static String   AlarmStatus      = "-";
static String   AlarmSwitch      = "-";
static String   AlarmStyle       = "color: black; font-size:14px";

// -----------------------------------------------------------------------------
// MapAlarmPage  — allocates AlarmList[].  Called from InitFileSystem().
// -----------------------------------------------------------------------------
void MapAlarmPage(){
	AlarmList = new PageVar[PAGE_VAR_ALARM];
	AlarmList[ALARM_STATUS].Var = new PageElement(&AlarmStatus, F("Alarm Status"),        "", &AlarmStyle, ALARM_STATUS + ID_ALARM);
	AlarmList[ALARM_SWITCH].Var = new PageElement(&AlarmSwitch, F("Switch Alarm On/Off"), "", &AlarmStyle, ALARM_SWITCH + ID_ALARM);
}

// -----------------------------------------------------------------------------
// handleAlarm  (GET /alarm)
// -----------------------------------------------------------------------------
void handleAlarm(AsyncWebServerRequest *request){
	if (!beginHtmlStream(request)) return;
	resetPageBuf();
	WT_StartPage();
	WT_SectionTitle("ALARM");          // same heading style as NETWORK
	WT_StartTable("DESCRIPTIONS", "INSTANT VALUES", "");   // as on HOME
	if (AlarmList)
		for (int i = 0; i < PAGE_VAR_ALARM; i++) WT_DisplayRow(&AlarmList[i]);
	WT_EndPageClass("info");
	resetHtmlBuf();
	appendHtmlStr(webHeadPage);
	append_FileAction(FA_MESS_06);
	appendMainPageSel(PS_ALARM);
	appendHtmlStr(webScriptTag);
	appendHtmlBuf(PageBuf, getPageBufLen());
	appendHtmlStr(webHTMLEnd);
	sendHtmlPage(request);
}
