// =============================================================================
// 10_Reports.cpp — Reports Page
// =============================================================================
// REPORTS shows the General Log, newest first (the whole file is on FILES).
// A project with its own data adds report pages here and a second tab row
// under REPORTS in appendMainPageSel() (08_Home.cpp).
// =============================================================================

#include <Arduino.h>
#include "all_includes.h"

#define RPT_LOG_LINES   100    // newest General Log lines shown

// HTML-escape one log line into HtmlBuf (log lines can hold SSIDs, file names).
static void appendEscaped(const String& s){
	char buf[8];
	for (size_t i = 0; i < s.length(); i++){
		char c = s[i];
		switch (c){
			case '<':  appendHtmlStr("&lt;");   break;
			case '>':  appendHtmlStr("&gt;");   break;
			case '&':  appendHtmlStr("&amp;");  break;
			case '\r': break;
			default:   buf[0] = c; buf[1] = '\0'; appendHtmlStr(buf); break;
		}
	}
}

// One pass over the file; the last RPT_LOG_LINES start offsets are kept in a
// ring, then those lines are read again newest first.  No big String in RAM.
static void appendGeneralLog(){
	static uint32_t pos[RPT_LOG_LINES];
	int count = 0;

	File lf = SPIFFS.open(StrGeneralLog, "r");
	if (lf){
		while (lf.available()){
			uint32_t at = lf.position();
			String s = lf.readStringUntil('\n');
			if (s.length() < 2) continue;
			pos[count % RPT_LOG_LINES] = at;
			count++;
		}
	}

	appendHtmlStr("<div style='padding:10px 8px 0'><b style='font-size:13px;color:#0f172a'>General Log (newest first)</b></div>"
	              "<table class='compact'><tr class='hd'><th style='text-align:left'>Date - Event</th></tr>");
	int shown = count < RPT_LOG_LINES ? count : RPT_LOG_LINES;
	for (int k = 0; k < shown; k++){
		lf.seek(pos[(count - 1 - k) % RPT_LOG_LINES]);
		String s = lf.readStringUntil('\n');
		appendHtmlStr("<tr><td style='text-align:left;white-space:normal'>");
		appendEscaped(s);
		appendHtmlStr("</td></tr>");
	}
	if (shown == 0)
		appendHtmlStr(Params && !Params->LogGeneralEvents
			? "<tr><td style='text-align:center'>(General Log is switched off on SETTINGS)</td></tr>"
			: "<tr><td style='text-align:center'>(nothing logged yet)</td></tr>");
	appendHtmlStr("</table>");
	if (lf) lf.close();

	char line[96];
	snprintf(line, sizeof(line), "%d lines in the log, the newest %d shown &mdash; the whole file is on FILES.", count, shown);
	appendHtmlStr("<p style='color:#475569;font-size:11px;padding:4px 8px'>");
	appendHtmlStr(line);
	appendHtmlStr("</p>");
}

// -----------------------------------------------------------------------------
// handleReports  (GET /reports)
// -----------------------------------------------------------------------------
void handleReports(AsyncWebServerRequest *request){
	if (!beginHtmlStream(request)) return;
	resetHtmlBuf();
	appendHtmlStr(webHeadPage);
	append_FileAction(FA_MESS_08);
	appendMainPageSel(PS_REPORTS);
	appendHtmlStr(webScriptTag);
	appendGeneralLog();
	appendHtmlStr(webHTMLEnd);
	sendHtmlPage(request);
}
