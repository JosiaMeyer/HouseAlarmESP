// =============================================================================
// 08_Home.cpp — Home Page Route Handler & Real-Time Status Maintenance
// =============================================================================

#include <Arduino.h>
#include "all_includes.h"

// -----------------------------------------------------------------------------
// handleRoot  (GET /)
// -----------------------------------------------------------------------------
void handleRoot(AsyncWebServerRequest *request){
	if (!beginHtmlStream(request)) return;

	UpdateHomeValues();
	WT_HomePage();
	resetHtmlBuf();
	appendHtmlStr(webHeadPage);
	append_FileAction(FA_MESS_06);
	appendMainPageSel(PS_HOME);
	appendHtmlStr(webScriptTag);
	appendHtmlBuf(PageBuf, getPageBufLen());
	// Demo: toggle the Test Output.  <button>, not <input>: UpdatePage() would send it.
	appendHtmlStr("<div class='btns'><button class='btn btn-bl' onclick='OutToggle()'>TOGGLE TEST OUTPUT</button></div>");
	appendHtmlStr(webHTMLEnd);

	sendHtmlPage(request);
}

// -----------------------------------------------------------------------------
// appendMainPageSel
// Main row:  HOME | ALARM | REPORTS | NETWORK | OTHER
// REPORTS opens the General Log (newest first).  A project with more reports
// adds a second row under it, as OTHER has.
// OTHER opens SETTINGS; on SETTINGS / FILES / NTFY / ABOUT a second row
// SETTINGS | FILES | NTFY | ABOUT shows the page.
// -----------------------------------------------------------------------------
static void navTab(bool act, const char* href, const char* label){
	if (act) { appendHtmlStr("<a class='act'>"); }
	else     { appendHtmlStr("<a href='"); appendHtmlStr(href); appendHtmlStr("'>"); }
	appendHtmlStr(label);
	appendHtmlStr("</a>");
}

void appendMainPageSel(int Index){
	bool reports = (Index == PS_REPORTS);
	bool other   = (Index == PS_SETTINGS || Index == PS_FILES || Index == PS_NTFY || Index == PS_ABOUT);
	appendHtmlStr("<div class='nav'>");
	navTab(Index == PS_HOME, "/", "HOME");
	if (NavAuthed)                    // alarm - not for outside visitors
		navTab(Index == PS_ALARM, "/alarm", "ALARM");
	if (NavAuthed)                    // REPORTS has the General Log (SSIDs, IPs) — not for outside visitors
		appendHtmlStr(reports ? "<a class='act' href='/reports'>REPORTS</a>" : "<a href='/reports'>REPORTS</a>");
	if (NavAuthed)                    // network details - not for outside visitors
		navTab(Index == PS_NETWORK, "/network", "NETWORK");
	if (NavAuthed)                    // home network or logged in (23_Access.cpp)
		appendHtmlStr(other ? "<a class='act' href='/settings'>OTHER</a>" : "<a href='/settings'>OTHER</a>");
	else if (AccessPasswordSet())     // outside, not logged in: LOGIN (hidden without a password)
		appendHtmlStr(Index == PS_LOGIN ? "<a class='act'>LOGIN</a>" : "<a href='/login'>LOGIN</a>");
	appendHtmlStr("</div>");
	if (!other) return;
	appendHtmlStr("<div class='nav sub'>");
	navTab(Index == PS_SETTINGS, "/settings", "SETTINGS");
	navTab(Index == PS_FILES,    "/files",    "FILES");
	navTab(Index == PS_NTFY,     "/ntfy",     "NTFY");
	navTab(Index == PS_ABOUT,    "/about",    "ABOUT");
	if (NavOutside) appendHtmlStr("<a href='/logout'>LOGOUT</a>");   // logged in from outside
	appendHtmlStr("</div>");
}

// -----------------------------------------------------------------------------
// WT_HomePage
// Writes the home-page WT parameter table into PageBuf.
// -----------------------------------------------------------------------------
void WT_HomePage(){
	resetPageBuf();
	WT_StartPage();
	WT_StartTable("DESCRIPTIONS", "INSTANT VALUES", "");

	WT_SectionHeader("Demo  (Test Input GPIO 4, Test Output GPIO 18)");
	for (int i = 0; i < PAGE_VAR_HOME; i++) WT_DisplayRow(&HomeList[i]);

	WT_EndPageClass("info");   // display-only: labels 45%, long values wrap
}

// -----------------------------------------------------------------------------
// MapHomePage
// Allocates the HomeList[] PageVar array.  Called from InitFileSystem().
// -----------------------------------------------------------------------------
void MapHomePage(){
	HomeList = new PageVar[PAGE_VAR_HOME];
	for (int i = 0; i < PAGE_VAR_HOME; i++)
	{
		switch(i)
		{
			case HOME_TEST_IN:
				HomeList[i].Var = new PageElement(&HomeTestIn,      F("Test Input"),              "", &HomeTestInStyle,  i+ID_HOME);
				break;
			case HOME_TEST_CHANGES:
				HomeList[i].Var = new PageElement(&HomeTestChanges, F("Input Changes Since Boot"), "", &HomeStyle,        i+ID_HOME);
				break;
			case HOME_TEST_OUT:
				HomeList[i].Var = new PageElement(&HomeTestOut,     F("Test Output"),             "", &HomeTestOutStyle, i+ID_HOME);
				break;
			case HOME_UPTIME:
				HomeList[i].Var = new PageElement(&HomeUptime,      F("Running For"),             "", &HomeStyle,        i+ID_HOME);
				break;
		}
	}
	MainPageObject = true;
}

// -----------------------------------------------------------------------------
// UpdateHomeValues
// Refreshes the variables bound to HomeList[] — SendHomePageValues() pushes
// whichever changed.  Cheap: called every 50 ms so the demo input shows at once.
// -----------------------------------------------------------------------------
void UpdateHomeValues(){
	bool open        = InPort[IIDX_TEST_IN].Input;          // pull-up: HIGH = OPEN
	HomeTestIn       = open ? "OPEN" : "CLOSED";
	HomeTestInStyle  = open ? ATT_GREY : ATT_GREEN;
	HomeTestChanges  = (int)TestInputChanges;
	bool on          = GetTestOutput();
	HomeTestOut      = on ? "ON" : "OFF";
	HomeTestOutStyle = on ? ATT_GREEN : ATT_GREY;

	uint32_t sec = millis() / 1000UL;
	char buf[32];
	snprintf(buf, sizeof(buf), "%lu d %02lu:%02lu:%02lu", (unsigned long)(sec / 86400UL),
	         (unsigned long)(sec / 3600UL % 24), (unsigned long)(sec / 60UL % 60), (unsigned long)(sec % 60));
	HomeUptime = buf;
}

// -----------------------------------------------------------------------------
// SendHomePageValues  (called every 50 ms from MaintainWebPageValues)
// -----------------------------------------------------------------------------
void SendHomePageValues(){
	UpdateHomeValues();
	for (int i = 0; i < PAGE_VAR_HOME; i++){
		if (HomeList[i].Var->HasChanged()){
			webParamUpdate(HomeList[i].Var->GetName(), HomeList[i].Var->GetID("V"), HomeList[i].Var->GetVarStyle());
			HomeList[i].Var->UpdateLast();
		}
	}
}

// -----------------------------------------------------------------------------
// MaintainHomePage  (called every 500 ms from MaintainWebService)
// -----------------------------------------------------------------------------
void MaintainHomePage(){
	if (!HomePageReady) {
		if (!TimerExpired(TIM_STABILIZE_DELAY)) return;
		HomePageReady = true;
	}
	UpdateHomeValues();
}
