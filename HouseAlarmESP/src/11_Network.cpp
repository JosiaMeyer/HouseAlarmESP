// =============================================================================
// 11_Network.cpp — Network Page
// =============================================================================
// NETWORK (main row, between REPORTS and OTHER): WiFi network, signal, IP,
// gateway, mDNS and MAC of this device, read at page load.  Below it the table
// of devices found by the network scan (11_NetScan.cpp).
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

// Devices table: /api/iplist (11_NetScan.cpp) drawn by the browser.  Only User
// input can be edited; SAVE sends the changed rows.  ed = edits not saved yet.
static const char netListHtml[] PROGMEM = R"HTML(
<div style='text-align:center;font-weight:800;letter-spacing:2px;color:#0284c7;font-size:15px;margin:14px 0 4px'>DEVICES ON THE NETWORK</div>
<style>#ipt td:first-child{white-space:nowrap;word-break:normal}#ipt td:nth-child(2){min-width:20ch;white-space:nowrap}#ipt th:nth-child(3),#ipt td:nth-child(3){width:3em;padding-left:2px;padding-right:2px;white-space:nowrap}#ipt input[type=text]{width:calc(120px + 3ch)}</style>
<div style='overflow-x:auto'><table class='grid compact' id='ipt'></table></div>
<table class='info'><tr><td>Last scan</td><td id='iplast'>-</td></tr></table>
<div class='btns'><button class='btn btn-gr' onclick='ipSave()'>SAVE</button></div>
<p id='ipmsg' style='text-align:center;color:#64748b;font-size:12px;margin:0 8px 8px'></p>
<script>
var ed={},ipBusy=false;
function ipMsg(t){document.getElementById('ipmsg').textContent=t;}
function ipLoad(){
	fetch('/api/iplist',{cache:'no-store'}).then(function(r){
		if(!r.ok)throw 0;
		var b=r.headers.get('X-Scan')==='1';
		return r.text().then(function(t){ipShow(t);
			if(b)ipMsg('Scanning the network now, this takes about a minute...');
			else if(ipBusy)ipMsg('Scan finished.');
			ipBusy=b;if(b)setTimeout(ipLoad,5000);});
	}).catch(function(){ipMsg('Could not read the list - trying again...');setTimeout(ipLoad,5000);});
}
function ipShow(t){
	var T=document.getElementById('ipt'),act=document.activeElement,foc=act&&act.dataset?act.dataset.ip:null,n=0;
	T.textContent='';
	function row(c,tag,cls){var tr=document.createElement('tr');if(cls)tr.className=cls;
		c.forEach(function(x){var e=document.createElement(tag);e.textContent=x;tr.appendChild(e);});T.appendChild(tr);return tr;}
	row(['IP Address','Mac Address','Det','Date and time added','User input'],'th','hd');
	t.split('\n').forEach(function(l){
		if(l.indexOf('Last scan: ')===0){document.getElementById('iplast').textContent=l.slice(11);return;}
		var p=l.split('|').map(function(x){return x.trim();});
		if(p.length<5||!/^\d+\.\d+\.\d+\.\d+$/.test(p[0]))return;
		n++;
		var td=document.createElement('td'),i=document.createElement('input');
		i.type='text';i.maxLength=60;i.dataset.ip=p[0];
		i.value=Object.prototype.hasOwnProperty.call(ed,p[0])?ed[p[0]]:p[4];
		i.oninput=function(){ed[p[0]]=i.value;ipMsg('Not saved yet - press SAVE');};
		td.appendChild(i);row(p.slice(0,4),'td').appendChild(td);
		if(foc===p[0])i.focus();
	});
	if(!n){var e=row(['No devices in the list yet'],'td').firstChild;e.colSpan=5;}
}
function ipSave(){
	var sent=Object.assign({},ed),k=Object.keys(sent);
	if(!k.length){ipMsg('Nothing changed');return;}
	ipMsg('Saving...');
	fetch('/api/ipnotes',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},
		body:'d='+encodeURIComponent(k.map(function(x){return x+'\t'+sent[x];}).join('\n'))})
	.then(function(r){return r.text();}).then(function(t){
		if(t!=='OK'){ipMsg('NOT saved: '+t);return;}
		k.forEach(function(x){if(ed[x]===sent[x])delete ed[x];});
		ipMsg('Saved');ipLoad();
	}).catch(function(){ipMsg('NOT saved - no connection to the device');});
}
ipLoad();
</script>)HTML";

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
	appendHtmlStr(netListHtml);
	if (!Params->SearchDevices)
		appendHtmlStr("<p style='text-align:center;color:#64748b;font-size:12px;margin:0 8px 8px'>The search is switched off. "
		              "Switch on &quot;Search for devices on the network&quot; under OTHER &gt; SETTINGS.</p>");
	appendHtmlStr(webHTMLEnd);
	sendHtmlPage(request);
}
