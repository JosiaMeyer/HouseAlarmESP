// =============================================================================
// 12_Settings.cpp — System Parameters & Settings Page
// =============================================================================

#include <Arduino.h>
#include "all_includes.h"
#include "12_SettingsHelp.h"

// =============================================================================
// AllParams — Object Factory & Persistence
// =============================================================================

void CreateAllParams(){
	Params = new AllParams;
	Params->ReadData();
	Params->WriteData();
	ApplyIoSettings();
	MapSettingsPage();
}

AllParams::AllParams()  {}
AllParams::~AllParams(){}

void AllParams::WriteData()
{
	String StrFileName = "/AllParams.json";
	File ChannelDataFile = SPIFFS.open(StrFileName, "w");
	DynamicJsonDocument doc(1024);

	doc["SysName"]          = SysName;
	doc["LogGeneralEvents"] = LogGeneralEvents;
	doc["SearchDevices"]    = SearchDevices;
	doc["ShowSysInfo"]      = ShowSysInfo;
	doc["ShowOtaInfo"]      = ShowOtaInfo;
	doc["RebootEnable1"]    = RebootEnable1;
	doc["RebootTime1"]      = RebootTime1;
	doc["TimeZone"]         = TimeZone;
	doc["DebounceMs"]       = DebounceMs;

	if (ChannelDataFile)
	{
		serializeJsonPretty(doc, ChannelDataFile);
		ChannelDataFile.close();
	}
}

void AllParams::ReadData()
{
	String StrFileName = "/AllParams.json";
	File ChannelDataFile = SPIFFS.open(StrFileName, "r");
	if (ChannelDataFile)
	{
		DynamicJsonDocument doc(1024);
		auto error = deserializeJson(doc, ChannelDataFile);
		if (!error)
		{
			if ( !doc["SysName"].isNull()          ){ SysName          = doc["SysName"].as<String>(); }
			if ( !doc["LogGeneralEvents"].isNull() ){ LogGeneralEvents = doc["LogGeneralEvents"].as<bool>(); }
			if ( !doc["SearchDevices"].isNull()    ){ SearchDevices    = doc["SearchDevices"].as<bool>(); }
			if ( !doc["ShowSysInfo"].isNull()      ){ ShowSysInfo      = doc["ShowSysInfo"].as<bool>(); }
			if ( !doc["ShowOtaInfo"].isNull()      ){ ShowOtaInfo      = doc["ShowOtaInfo"].as<bool>(); }
			if ( !doc["RebootEnable1"].isNull()    ){ RebootEnable1    = doc["RebootEnable1"].as<bool>(); }
			if ( !doc["RebootTime1"].isNull()      ){ RebootTime1      = doc["RebootTime1"].as<String>(); }
			if ( !doc["TimeZone"].isNull()         ){ TimeZone         = doc["TimeZone"].as<String>(); }
			if ( !doc["DebounceMs"].isNull()       ){ DebounceMs       = doc["DebounceMs"].as<int>(); }
		}
		else
		{
			SaveGenReport F(" File Error open File AllParams.json");
		}
		ChannelDataFile.close();
	}
}

// =============================================================================
// Settings Page — PageVar Mapping
// =============================================================================

void MapSettingsPage(){
	SettingsList = new PageVar[PAGE_VAR_SETTINGS];
	for (int i=0; i < PAGE_VAR_SETTINGS; i++)
	{
		switch(i)
		{
			case SET_SYSNAME:
				SettingsList[i].Var = new PageElement(&Params->SysName, F("System Name"), "", &SetStyle, i+ID_SETTINGS);
				break;
			case SET_LOG_GENERAL:
				SettingsList[i].Var = new PageElement(&Params->LogGeneralEvents, F("Log General Events"), "", &SetStyle, i+ID_SETTINGS);
				break;
			case SET_REBOOT_EN1:
				SettingsList[i].Var = new PageElement(&Params->RebootEnable1, F("Enable Reboot"), "", &SetStyle, i+ID_SETTINGS);
				break;
			case SET_REBOOT_TIME1:
				SettingsList[i].Var = new PageElement(&Params->RebootTime1, F("Scheduled Reboot @ Time"), "", &SetStyle, i+ID_SETTINGS);
				break;
			case SET_SHOW_SYSINFO:
				SettingsList[i].Var = new PageElement(&Params->ShowSysInfo, F("Show Memory & Tasks on ABOUT"), "", &SetStyle, i+ID_SETTINGS);
				break;
			case SET_SHOW_OTA:
				SettingsList[i].Var = new PageElement(&Params->ShowOtaInfo, F("Show PC Upload (OTA) on ABOUT"), "", &SetStyle, i+ID_SETTINGS);
				break;
			case SET_TIME_ZONE:
				SettingsList[i].Var = new PageElement(&Params->TimeZone, F("Time Zone (daylight saving automatic)"), "", &SetStyle, i+ID_SETTINGS);
				SettingsList[i].Var->SetStringToSelect(TZ_OPTION_COUNT);
				for (int k = 0; k < TZ_OPTION_COUNT; k++) SettingsList[i].Var->AddOption(TZ_OPTIONS[k].label);
				break;
			case SET_DEBOUNCE:
				SettingsList[i].Var = new PageElement(&Params->DebounceMs, F("Test Input Debounce (ms)"), "", &SetStyle, i+ID_SETTINGS);
				SettingsList[i].Var->SetRange(5, 2000, 5);
				break;
		}
	}
}

// =============================================================================
// Settings Web Page — Route Handler
// =============================================================================

void handleSettings(AsyncWebServerRequest *request){
	if (!beginHtmlStream(request)) return;
	WT_SETUP_Settings();
	resetHtmlBuf();
	appendHtmlStr(webHeadPage);
	append_FileAction(FA_MESS_06);
	appendMainPageSel(PS_SETTINGS);
	appendHtmlStr(webScriptTag);
	// General Log on / off, applied at once (not with UPDATE).
	appendHtmlStr("<div id='log' class='mode' style='background:#475569;justify-content:space-between'>"
	              "<span><span id='Llog'>Log General Events</span></span><label class='sw noupd'>OFF / ON"
	              "<input type='checkbox' onchange='LogSwitch(this)'");
	appendHtmlStr(Params->LogGeneralEvents ? " checked" : "");
	appendHtmlStr("><i></i></label></div>");
	// Search for devices on / off, same look and also applied at once.
	appendHtmlStr("<div id='search' class='mode' style='background:#475569;justify-content:space-between'>"
	              "<span><span id='Lsearch'>Search for devices on the network</span></span><label class='sw noupd'>OFF / ON"
	              "<input type='checkbox' onchange='SearchSwitch(this)'");
	appendHtmlStr(Params->SearchDevices ? " checked" : "");
	appendHtmlStr("><i></i></label></div>");
	appendHtmlBuf(PageBuf, getPageBufLen());
	// "?" help beside each row — after the table script, which creates the labels.
	appendHtmlStr(("<script>var SETHELP_BASE=" + String(ID_SETTINGS) + ";</script>").c_str());
	// /sethelp.js is gzipped and cached.
	appendHtmlStr("<script src='/sethelp.js?v=" WEBV_SETHELP "'></script>");
	// One row of buttons.  <button>, not <input type=button>: UpdatePage()
	// sends every <input> on the page, and these must not be among them.
	appendHtmlStr("<div class='btns'>"
	              "<button class='btn btn-bl' onclick='UpdatePage()'>UPDATE</button>"
	              "<button class='btn btn-rd' onclick='ButtonReboot()'>REBOOT</button>"
	              "</div>");
	appendWifiNetsSection();     // WiFi networks: list, DELETE, ADD (05_WiFi.cpp)
	// START FRESH — after installation / testing: wipe the logged data,
	// keep every setting.  POST (not a link) so nothing can trigger it by loading a URL.
	appendHtmlStr("<div class='btns'>"
	              "<button class='btn btn-rd' onclick=\"StartFresh()\">START FRESH</button>"
	              "</div>"
	              "<p style='text-align:center;color:#64748b;font-size:11px;margin:0 8px 8px'>"
	              "Clears the General Log. "
	              "Keeps all settings, NTFY and WiFi. The device restarts.</p>"
	              "<script>function StartFresh(){"
	              "if(!confirm('START FRESH?\\n\\nThis deletes the General Log.\\nSettings are kept.\\n\\nThis cannot be undone.'))return;"
	              "fetch('/startfresh',{method:'POST'}).then(function(){"
	              "document.body.innerHTML='<h3 style=\"text-align:center;margin-top:40px\">Starting fresh &mdash; the device is restarting&hellip;</h3>';"
	              "setTimeout(function(){location.href='/';},15000);});}</script>");
	if (!NavOutside) appendAccessSection();   // remote access password — home network only (23_Access.cpp)
	appendHtmlStr(webHTMLEnd);
	sendHtmlPage(request);
}

// =============================================================================
// START FRESH  (POST /startfresh, SETTINGS button)
// Runs in async_tcp — only raises a flag; MaintainStartFresh() (loop) deletes
// the data files and restarts, so nothing in RAM can write old totals back.
// Kept: AllParams.json, NTFY.json, the WiFi files, About.json,
// FormatComplete.txt.  A project adds its own data files to the list.
// =============================================================================
static volatile bool startFreshRequested = false;

void handleStartFresh(AsyncWebServerRequest *request){
	startFreshRequested = true;
	request->send(200, "text/plain", "OK");
}

// Called every 10 ms from loop().
void MaintainStartFresh(){
	if (!startFreshRequested) return;
	startFreshRequested = false;
	SPIFFS.remove(StrGeneralLog);
	SaveGenReport F("START FRESH: General Log cleared (settings kept)");
	delay(300);          // let the browser get its reply
	ESP.restart();
}

// =============================================================================
// Settings Page — WT_* Table Builder & WebSocket Handlers
// =============================================================================

void WT_SETUP_Settings(){
	resetPageBuf();
	WT_StartPage();
	WT_StartTable("Parameter Description", "Value", "");

	for (int i=0; i < PAGE_VAR_SETTINGS_BASE; i++)
	{
		WT_EditRow(&SettingsList[i]);
	}
	WT_EditRow(&SettingsList[SET_TIME_ZONE]);
	WT_EditRow(&SettingsList[SET_SHOW_SYSINFO]);
	WT_EditRow(&SettingsList[SET_SHOW_OTA]);
	WT_CheckEditRow(&SettingsList[SET_REBOOT_EN1], &SettingsList[SET_REBOOT_TIME1], "time");

	WT_SectionHeader("Demo");
	WT_EditRow(&SettingsList[SET_DEBOUNCE]);

	WT_EndPage();
}

void SendSettingsPageValues(){
	for (int i=0; i < PAGE_VAR_SETTINGS; i++)
	{
		if(SettingsList[i].Var->HasChanged())
		{
			webParamUpdate(SettingsList[i].Var->GetName(),
			               SettingsList[i].Var->GetID(""),
			               SettingsList[i].Var->GetVarStyle());
			SettingsList[i].Var->UpdateLast();
		}
	}
}

// SETTINGS switch (WebSocket {"LOG":"on"/"off"}, from loop): save and reload.
// The "off" line is written before logging stops, so the log shows why it ends.
void SetLogGeneral(uint32_t clientId, bool on){
	if (on != Params->LogGeneralEvents){
		if (!on) SaveGenReport F("General Log switched off");
		Params->LogGeneralEvents = on;
		Params->WriteData();
		if (on) SaveGenReport F("General Log switched on");
	}
	ws.text(clientId, "{\"type\":\"reload\"}");
}

// SETTINGS switch (WebSocket {"SEARCH":"on"/"off"}, from loop): save and reload.
void SetSearchDevices(uint32_t clientId, bool on){
	if (on != Params->SearchDevices){
		Params->SearchDevices = on;
		Params->WriteData();
		if (on) RequestNetScan();     // scan at once (11_NetScan.cpp)
	}
	ws.text(clientId, "{\"type\":\"reload\"}");
}

void UpdateSettingsPageValues(uint32_t clientId, JsonObject *root){
	String oldTz   = Params->TimeZone;

	for (JsonPair kv : *root){
		for (int i=0; i < PAGE_VAR_SETTINGS; i++)
		{
			if(SettingsList[i].Var->GetID("") == kv.key().c_str())
			{
				SettingsList[i].Var->SetName(String(kv.value().as<const char*>()));
			}
		}
	}

	WebMessUpdate(clientId, "Parameters Updated!", "color: red", true);
	Params->WriteData();
	ApplyIoSettings();
	if (Params->TimeZone != oldTz){
		ApplyTimeZone();     // new zone at once, no restart (02_Time.cpp)
		SaveGenReport("Time zone set to " + Params->TimeZone);
	}
	UpdateTimerTimes();
}
