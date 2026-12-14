// =============================================================================
// 11_Network.cpp — Network Page
// =============================================================================
// NETWORK (main row, between REPORTS and OTHER): WiFi network, signal, IP,
// gateway, mDNS and MAC of this device, read at page load.
// =============================================================================

#include <Arduino.h>
#include "all_includes.h"

// Writes the read-only NETWORK table into PageBuf (was on ABOUT until 0.1.4).
static void buildNetworkTable(){
	String ssid   = WiFi.SSID() + "  (" + WiFiSource + ")";
	String gw     = WiFi.gatewayIP().toString() + "  /  " + WiFi.subnetMask().toString();
	String mac    = WiFi.macAddress();
	String mdns   = "http://" + WiFiHostName() + ".local/";
	String rssi   = String(WiFi.RSSI()) + " dBm";   // at page load
	String ip     = WiFi.localIP().toString();

	resetPageBuf();
	WT_StartPage();
	WT_SectionTitle("NETWORK");
	aboutRow("NET_L1", "WiFi Network",       "NET_V1", ssid.c_str());
	aboutRow("NET_L6", "Signal (dBm)",       "NET_V6", rssi.c_str());
	aboutRow("NET_L2", "IP Address",         "NET_V2", ip.c_str());
	aboutRow("NET_L3", "Gateway / Subnet",   "NET_V3", gw.c_str());
	aboutRow("NET_L4", "mDNS",               "NET_V4", mdns.c_str());
	aboutRow("NET_L5", "MAC Address",        "NET_V5", mac.c_str());
	WT_EndPageClass("info");   // display-only: labels 45%, long values wrap
}

// -----------------------------------------------------------------------------
// handleNetwork  (GET /network)
// -----------------------------------------------------------------------------
void handleNetwork(AsyncWebServerRequest *request){
	if (!beginHtmlStream(request)) return;
	buildNetworkTable();
	resetHtmlBuf();
	appendHtmlStr(webHeadPage);
	append_FileAction(FA_MESS_06);
	appendMainPageSel(PS_NETWORK);
	appendHtmlStr(webScriptTag);
	appendHtmlBuf(PageBuf, getPageBufLen());
	// NETWORK → mDNS as a clickable link.  The rows are drawn by wss.js as plain
	// text, so wait for the cell (NET_V4) and wrap its text in an <a>.
	appendHtmlStr("<script>(function m(n){var e=document.getElementById('NET_V4');"
				  "if(!e||!e.textContent){if(n<50)setTimeout(function(){m(n+1);},100);return;}"
				  "var u=e.textContent.trim(),a=document.createElement('a');a.href=u;a.textContent=u;"
				  "a.style.color='#0284c7';e.textContent='';e.appendChild(a);})(0);</script>");
	appendHtmlStr(webHTMLEnd);
	sendHtmlPage(request);
}
