// =============================================================================
// forward_decls.h — Cross-File Function Forward Declarations
// =============================================================================
#pragma once

// ─── 01_Main.cpp ─────────────────────────────────────────────────────────────
void InitHardware();
void WatchdogSetup();
void ISRwatchdog();
void LEDToggle();
void MaintainLedCycle();     // LED 5 s on / 30 s off + serial count (01_Main.cpp)
void MaintainGatewayWatch();
void Heartbeat(bool on);
void HeartbeatToggle();
void UpdateTimerTimes();

// ─── 02_Time.cpp ─────────────────────────────────────────────────────────────
void SetupTime();
void MaintainTimers();
void MaintainScheduledReboot();
void MaintainHeapGuard();
void LogWatchdogReboot();
void UpdateWebPageTime();
void CompileDateTime();
void reduce_file(String filename, int Entries);
void activateTimer(int index);
void deactivateTimer(int index);
bool TimerExpired(int index);
void SetValueAndAtivate(String Units, int TimerUnits, int index);
void SetTimerValue(int Units, int index);
int  RemainingSec(int index);
int  RemainingMin(int index);

String GetCurrentDateAndTime();
String GetCurrentDate(int daysOffset);
String GetCurrentTime();
String IncrementDateWithOneDay(String date);
String AddTimeToCurrentDateTime(String baseDateTime, String period);
bool   TimeValid();                 // NTP has set the clock

// ─── 03_Files.cpp ─────────────────────────────────────────────────────────────
extern String FSInitLog;
void   InitFileSystem();
void   FilesPage(AsyncWebServerRequest *request);
void   handleApiFiles(AsyncWebServerRequest *request);
void   handleFileView(AsyncWebServerRequest *request);
void   handleFileDeleteJson(AsyncWebServerRequest *request);
void   File_Download(AsyncWebServerRequest *request);
void   handleFileUpload(AsyncWebServerRequest *request, String filename, size_t index, uint8_t *data, size_t len, bool final);

// ─── 04_WebPages.cpp ──────────────────────────────────────────────────────────
bool   beginHtmlStream(AsyncWebServerRequest *request);
void   SetupWebPage();
void   MaintainWebPage();
void   MaintainWebService();
void   handleWssJs(AsyncWebServerRequest *request);
void   handleThemeJs(AsyncWebServerRequest *request);
void   handleSetHelpJs(AsyncWebServerRequest *request);
void   handleFilesHelpJs(AsyncWebServerRequest *request);
void   webSocketEvent(AsyncWebSocket *server, AsyncWebSocketClient *client, AwsEventType type, void *arg, uint8_t *data, size_t len);
void   webParamUpdate(const String& Name, const String& ID, const String& ATT, const char* ATTName = "style");
void   UnpackJsonPayload(uint32_t clientId, uint8_t * payload, size_t length);
void   WebMessUpdate(uint32_t clientId, const String& Mess, const String& Att, bool Reset);
void   UpdateSelectMessDelay();
void   append_FileAction(int ReqMess);
void   WT_StartTable(const char* Hdr1, const char* Hdr2, const char* Hdr3);
void   WT_Column(int WT_Type, int WT_Begin, int WT_Finish, const char* Type, const char* Labval, const char* ID, const char* Style, PageVar *ListObj, const char* ExtraAttrs = "");
void   WT_AutoColumn(int WT_Type, int WT_Begin, int WT_Finish, PageVar *pv, const char* IDPrefix = "", const char* ExtraAttrs = "");
void   WT_DisplayRow(PageVar *pv);
void   WT_EditRow(PageVar *pv, const char* typeOverride = "", const char* ExtraAttrs = "");
void   WT_CheckEditRow(PageVar *cbPv, PageVar *valPv, const char* typeOverride = "");
void   WT_RightCheckRow(PageVar *pv);
void   WT_StartPage();
void   WT_EndPage();
void   WT_EndPageClass(const char* cls);
void   WT_Header(const char* Header);
void   WT_SectionHeader(const char* Header);
void   WT_SectionTitle(const char* Title);   // blue centred heading row (ABOUT)
void   WT_StartLine();
void   WT_EndLine();
void   WT_StartLabel();
void   WT_StartLabelEmpty();
void   WT_StartInput();
void   WT_StartInputEmpty();
void   WT_NextColumn();
void   WT_EndCell();
void   WT_TypeCell(const char* Type);
void   WT_TextLabel(const char* Txt);
void   WT_ValueInput(const char* Val);
void   WT_IDCell(const char* ID);
void   WT_AttrsStart();
void   WT_Attr(const char* n, const char* v);
void   WT_AttrsEnd();
void   WT_OptionsStart();
void   WT_OptionsValues(const char* AVal);
void   WT_OptionsEnd();

// ─── 05_ThisSystem.cpp ────────────────────────────────────────────────────────
void SetupSystemIOs();
void PinDebounce();
void MaintainWebPageValues();
void AddRoutes();
void SetTestOutput(bool on);       // demo
bool GetTestOutput();
void ApplyIoSettings();
void MaintainDemoIO();

// ─── 05_WiFi.cpp ──────────────────────────────────────────────────────────────
bool   SetupWiFi();
String WiFiHostName();
void   appendWifiNetsSection();
void   handleWifiNetAdd(AsyncWebServerRequest *request);
void   handleWifiNetDelete(AsyncWebServerRequest *request);
void   MaintainWifiNets();
void   handleWifiScan(AsyncWebServerRequest *request);
void   MaintainWifiResetButton();
bool   WifiResetButtonActive();

// ─── 22_Update.cpp ────────────────────────────────────────────────────────────
void   handleFwCheck(AsyncWebServerRequest* r);
void   handleFwInstall(AsyncWebServerRequest* r);
void   handleFwRollback(AsyncWebServerRequest* r);
void   MaintainFwUpdate();
void   SendFwValues();
void   appendFwUpdateBlock();

// ─── 08_Home.cpp ──────────────────────────────────────────────────────────────
void   handleRoot(AsyncWebServerRequest *request);
void   appendMainPageSel(int Index);
void   WT_HomePage();
void   MapHomePage();
void   UpdateHomeValues();
void   SendHomePageValues();
void   MaintainHomePage();

// ─── 10_Reports.cpp ───────────────────────────────────────────────────────────
void   handleReports(AsyncWebServerRequest *request);

// ─── 09_Alarm.cpp ─────────────────────────────────────────────────────────────
void   handleAlarm(AsyncWebServerRequest *request);
void   MapAlarmPage();
void   RequestAlarmToggle();
void   RequestOutdoorToggle();
void   RequestOlarmToggle();
void   MaintainAlarm();
void   SendAlarmPageValues();

// ─── 11_Network.cpp ───────────────────────────────────────────────────────────
void   handleNetwork(AsyncWebServerRequest *request);

// ─── 11_NetScan.cpp ───────────────────────────────────────────────────────────
void   SetupNetScan();
void   RequestNetScan();
void   MaintainNetScan();
void   handleIpList(AsyncWebServerRequest *request);
void   handleIpNotes(AsyncWebServerRequest *request);

// ─── 23_Access.cpp ────────────────────────────────────────────────────────────
bool   AccessIsLocal(AsyncWebServerRequest* request);
bool   AccessAllowed(AsyncWebServerRequest* request);
bool   AccessPasswordSet();
ArRequestHandlerFunction AccessGuard(ArRequestHandlerFunction f);
ArRequestHandlerFunction AccessOpen(ArRequestHandlerFunction f);
ArUploadHandlerFunction  AccessGuardUpload(ArUploadHandlerFunction f);
void   AccessWsConnect(uint32_t id, AsyncWebServerRequest* request);
void   AccessWsDisconnect(uint32_t id);
bool   AccessWsAllowed(uint32_t id);
void   AccessLoad();
void   MaintainAccess();
void   handleLogin(AsyncWebServerRequest* request);
void   handleLogout(AsyncWebServerRequest* request);
void   handleSetPass(AsyncWebServerRequest* request);
void   appendAccessSection();
void   appendAccessInfo(AsyncWebServerRequest* request);

// ─── 12_Settings.cpp ──────────────────────────────────────────────────────────
void   CreateAllParams();
void   MapSettingsPage();
void   handleSettings(AsyncWebServerRequest *request);
void   WT_SETUP_Settings();
void   SendSettingsPageValues();
void   UpdateSettingsPageValues(uint32_t clientId, JsonObject *root);
void   handleStartFresh(AsyncWebServerRequest *request);
void   MaintainStartFresh();
void   SetLogGeneral(uint32_t clientId, bool on);
void   SetSearchDevices(uint32_t clientId, bool on);

// ─── 13_Ntfy.cpp ──────────────────────────────────────────────────────────────
void   CreateNtfyParams();
void   MapNtfyPage();
void   handleNtfy(AsyncWebServerRequest *request);
void   WT_SETUP_Ntfy();
void   SendNtfyPageValues();
void   UpdateNtfyPageValues(uint32_t clientId, JsonObject *root);
void   MaintainNtfy();
void   MaintainWsCommands();
void   MessageNTFY(String message);
void   appendNtfyTestButton();
void   handleTestNtfy(AsyncWebServerRequest *request);

// ─── 15_About.cpp ─────────────────────────────────────────────────────────────
void   SetupAbout();
void   SetupVersionHistory();   // 24_VersionHistory.cpp
void   SetupOTA();
void   handleAbout(AsyncWebServerRequest *request);
void   aboutRow(const char* idL, const char* label, const char* idV, const char* value, const char* style = "");
void   handleApiSysInfo(AsyncWebServerRequest *request);

// ─── main.cpp ─────────────────────────────────────────────────────────────────
void PrintTestMsg(String Message, uint32_t seconds);
