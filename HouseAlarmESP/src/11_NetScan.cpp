// =============================================================================
// 11_NetScan.cpp — Search for devices on the network -> /IPAddresslist.txt
// =============================================================================
// Runs while SETTINGS "Search for devices on the network" is on: at once when
// it is switched on, then once a day after midnight (00:01).  A device that was
// off or restarting at that time scans as soon as it can on the same day.
//
// The scan is its own task (about a minute), so loop() and the web pages keep
// running.  It asks every address of the own network (the own /24 at most) for
// its MAC with ARP, then asks the devices found for a name: mDNS, NetBIOS and
// the router's DNS.
//
// File format and merge rules: 11_NetScanLogic.h.  The file is read / written
// under listLock: the scan task and SAVE on NETWORK (async_tcp) both use it.
// =============================================================================

#include <Arduino.h>
#include "all_includes.h"
#include "11_NetScanLogic.h"
#include <memory>
#include <esp_netif.h>
#include <esp_netif_net_stack.h>
#include <lwip/etharp.h>
#include <lwip/sockets.h>

static const char* IPLIST_FILE = "/IPAddresslist.txt";
static const char* IPLIST_TEMP = "/IPAddresslist.tmp";

#define SCAN_PASSES        3       // sleeping phones do not answer every time
#define SCAN_BATCH         6       // addresses asked at once (the ARP table holds 10)
#define SCAN_BATCH_MS    300
#define SCAN_RETRY_MS 600000UL     // after a failed scan

enum { SCAN_IDLE, SCAN_RUNNING, SCAN_OK, SCAN_FAILED };
static volatile int  scanState   = SCAN_IDLE;
static volatile bool scanRequest = false;
static volatile int  scanCount   = 0;
static char          scanDay[12] = "";      // "14 Dec 2026" of the last scan; written by loop() only
static SemaphoreHandle_t listLock = nullptr;

static std::string timeText(){
	time_t t = time(nullptr);
	struct tm tmNow;
	char b[24];
	localtime_r(&t, &tmNow);
	strftime(b, sizeof(b), "%d %b %Y %H:%M:%S", &tmNow);
	return b;
}

// ─── File (call with listLock held) ──────────────────────────────────────────
static void loadList(std::vector<NetRow>& rows, std::string& lastScan){
	// Only the temp file there = power went off between remove and rename.
	const char* path = SPIFFS.exists(IPLIST_FILE) ? IPLIST_FILE : IPLIST_TEMP;
	std::string text;
	if (SPIFFS.exists(path)){
		File f = SPIFFS.open(path, "r");
		if (f){
			char buf[256];
			size_t n;
			while (text.size() < 100000 && (n = f.read((uint8_t*)buf, sizeof(buf))) > 0 && n <= sizeof(buf)) text.append(buf, n);
			f.close();
		}
	}
	netParseList(text, rows, lastScan);
}

static bool saveList(const std::vector<NetRow>& rows, const std::string& lastScan){
	std::string text = netFormatList(rows, lastScan);
	File f = SPIFFS.open(IPLIST_TEMP, "w");
	if (!f) return false;
	size_t n = f.write((const uint8_t*)text.data(), text.size());
	f.close();
	if (n != text.size()){ SPIFFS.remove(IPLIST_TEMP); return false; }
	SPIFFS.remove(IPLIST_FILE);
	return SPIFFS.rename(IPLIST_TEMP, IPLIST_FILE);
}

// ─── ARP (lwIP is only touched inside its own thread) ────────────────────────
struct ArpScan {
	struct netif* nif;
	uint32_t net;              // a.b.c.0
	uint8_t  ask[SCAN_BATCH];
	int      asks;
	uint8_t  mac[256][6];
	bool     found[256];
};

static esp_err_t arpAsk(void* ctx){
	ArpScan* a = (ArpScan*)ctx;
	for (int i = 0; i < a->asks; i++){
		ip4_addr_t ip;
		ip.addr = htonl(a->net | a->ask[i]);
		etharp_request(a->nif, &ip);
	}
	return ESP_OK;
}

static esp_err_t arpRead(void* ctx){
	ArpScan* a = (ArpScan*)ctx;
	for (size_t i = 0; i < ARP_TABLE_SIZE; i++){
		ip4_addr_t* ip;
		struct netif* nif;
		struct eth_addr* eth;
		if (!etharp_get_entry(i, &ip, &nif, &eth) || nif != a->nif) continue;
		uint32_t h = ntohl(ip->addr);
		if ((h & 0xFFFFFF00UL) != a->net) continue;
		memcpy(a->mac[h & 255], eth->addr, 6);
		a->found[h & 255] = true;
	}
	return ESP_OK;
}

// ─── Names ───────────────────────────────────────────────────────────────────
struct NetNames { std::string mdns, nb, group, dns; };

static void sendUdp(int s, uint32_t ip, uint16_t port, const std::string& p){
	struct sockaddr_in to = {};
	to.sin_family = AF_INET;
	to.sin_port = htons(port);
	to.sin_addr.s_addr = htonl(ip);
	sendto(s, p.data(), p.size(), 0, (struct sockaddr*)&to, sizeof(to));
}

static void askNames(const std::vector<NetRow>& rows, std::vector<NetNames>& names, uint32_t gateway){
	int s = socket(AF_INET, SOCK_DGRAM, 0);
	if (s < 0) return;
	struct timeval tv = { 0, 50000 };
	setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
	static uint8_t buf[600];                       // only one scan runs at a time
	const size_t STEP = 4;                         // devices asked at once
	for (size_t first = 0; first < rows.size(); first += STEP){
		size_t end = std::min(rows.size(), first + STEP);
		for (int round = 0; round < 2; round++){   // UDP: ask twice
			for (size_t i = first; i < end; i++){
				std::string q = netPtrQuery(i + 1, rows[i].ip);
				if (names[i].mdns.empty()){
					sendUdp(s, 0xE00000FBUL, 5353, q);   // 224.0.0.251
					sendUdp(s, rows[i].ip, 5353, q);
				}
				if (names[i].nb.empty()) sendUdp(s, rows[i].ip, 137, netNbQuery(i + 1));
				if (names[i].dns.empty() && gateway) sendUdp(s, gateway, 53, q);
			}
			uint32_t t = millis();
			while (millis() - t < 700){
				struct sockaddr_in from = {};
				socklen_t fl = sizeof(from);
				int n = recvfrom(s, buf, sizeof(buf), 0, (struct sockaddr*)&from, &fl);
				if (n < 12){ delay(1); continue; }
				size_t id = (size_t)buf[0] << 8 | buf[1];   // the number sent with the question
				if (id < 1 || id > rows.size()) continue;
				NetNames& nm = names[id - 1];
				uint32_t src = ntohl(from.sin_addr.s_addr);
				uint16_t port = ntohs(from.sin_port);
				if      (port == 5353 && nm.mdns.empty())                              nm.mdns = netPtrAnswer(buf, n);
				else if (port == 53  && src == gateway && nm.dns.empty())              nm.dns  = netPtrAnswer(buf, n);
				else if (port == 137 && src == rows[id - 1].ip && nm.nb.empty())       netNbAnswer(buf, n, nm.nb, nm.group);
			}
		}
	}
	close(s);
}

// ─── Scan task ───────────────────────────────────────────────────────────────
static bool runScan(){
	esp_netif_t* en = WiFi.STA.netif();
	if (!en || WiFi.status() != WL_CONNECTED) return false;
	uint32_t self = ntohl((uint32_t)WiFi.localIP());
	uint32_t mask = ntohl((uint32_t)WiFi.subnetMask());
	uint32_t gw   = ntohl((uint32_t)WiFi.gatewayIP());
	if (!self) return false;
	std::unique_ptr<ArpScan> a(new (std::nothrow) ArpScan());
	if (!a) return false;
	a->nif = (struct netif*)esp_netif_get_netif_impl(en);
	a->net = self & 0xFFFFFF00UL;
	if (!a->nif) return false;

	mask |= 0xFFFFFF00UL;                          // a larger network: only the own /24
	uint32_t lo = (self & mask) + 1, hi = (self | ~mask) - 1;
	for (int pass = 0; pass < SCAN_PASSES; pass++){
		uint32_t ip = lo;
		while (ip <= hi){
			a->asks = 0;
			for (; ip <= hi && a->asks < SCAN_BATCH; ip++)
				if (ip != self && !a->found[ip & 255]) a->ask[a->asks++] = ip & 255;
			if (!a->asks) break;
			esp_netif_tcpip_exec(arpAsk, a.get());
			for (int t = 0; t < SCAN_BATCH_MS; t += 30){
				delay(30);
				esp_netif_tcpip_exec(arpRead, a.get());
			}
		}
	}

	std::vector<NetRow> found;
	for (uint32_t ip = lo; ip <= hi; ip++){
		if (ip == self || !a->found[ip & 255]) continue;
		NetRow r;
		char m[18];
		const uint8_t* b = a->mac[ip & 255];
		snprintf(m, sizeof(m), "%02X:%02X:%02X:%02X:%02X:%02X", b[0], b[1], b[2], b[3], b[4], b[5]);
		r.ip  = ip;
		r.mac = m;
		found.push_back(r);
	}
	a.reset();
	// Nobody there, or WiFi lost on the way: do not mark everything "no".
	if (found.empty() || WiFi.status() != WL_CONNECTED || ntohl((uint32_t)WiFi.localIP()) != self) return false;

	std::vector<NetNames> names(found.size());
	askNames(found, names, gw);
	for (size_t i = 0; i < found.size(); i++){
		NetRow& r = found[i];
		if (r.ip == gw) r.other = "Gateway";
		netPutName(r, names[i].mdns, "mDNS: ");
		netPutName(r, names[i].nb,   "NetBIOS: ");
		netPutName(r, names[i].dns,  "DNS: ");
		if (!names[i].group.empty()) netAddOther(r, "Workgroup: " + names[i].group);
	}
	NetRow me;
	me.ip    = self;
	me.mac   = WiFi.macAddress().c_str();
	me.name  = WiFiHostName().c_str();
	me.other = "This device";
	found.push_back(me);

	std::string now = timeText(), last;
	std::vector<NetRow> rows;
	xSemaphoreTake(listLock, portMAX_DELAY);
	loadList(rows, last);
	netMerge(rows, found, now);
	bool ok = saveList(rows, now);
	xSemaphoreGive(listLock);
	scanCount = found.size();
	return ok;
}

static void scanTask(void*){
	bool ok = runScan();
	DEBUG_PRINTF("Network scan: task stack left %u B\n", (unsigned)uxTaskGetStackHighWaterMark(nullptr));
	scanState = ok ? SCAN_OK : SCAN_FAILED;
	vTaskDelete(nullptr);
}

// SETTINGS switch turned on (12_Settings.cpp).
void RequestNetScan(){ scanRequest = true; }

// Called once from setup() after the file system is up.
void SetupNetScan(){
	listLock = xSemaphoreCreateMutex();
	std::vector<NetRow> rows;
	std::string last;
	loadList(rows, last);
	strlcpy(scanDay, last.substr(0, 11).c_str(), sizeof(scanDay));
}

// Called every 10 ms from loop(): starts the scans, logs the result.
void MaintainNetScan(){
	static uint32_t lastMs = 0, failedMs = 0;
	static bool failed = false;
	if (millis() - lastMs < 500) return;
	lastMs = millis();

	if (scanState == SCAN_OK || scanState == SCAN_FAILED){
		failed   = scanState == SCAN_FAILED;
		failedMs = millis();
		if (!failed) strlcpy(scanDay, timeText().substr(0, 11).c_str(), sizeof(scanDay));
		SaveGenReport(failed ? String("Network scan failed - next try in 10 minutes")
		                     : "Network scan: " + String(scanCount) + " devices found");
		scanState = SCAN_IDLE;
	}
	if (!Params->SearchDevices){ scanRequest = false; return; }
	if (scanState != SCAN_IDLE || !listLock || FwBusy || !TimeValid() || WiFi.status() != WL_CONNECTED) return;

	time_t t = time(nullptr);
	struct tm tmNow;
	localtime_r(&t, &tmNow);
	bool daily = timeText().compare(0, 11, scanDay) != 0      // not scanned today yet
	          && (tmNow.tm_hour > 0 || tmNow.tm_min >= 1)
	          && millis() > 60000UL
	          && (!failed || millis() - failedMs > SCAN_RETRY_MS);
	if (!scanRequest && !daily) return;
	scanState = SCAN_RUNNING;
	scanRequest = false;
	if (xTaskCreatePinnedToCore(scanTask, "netscan", 8192, nullptr, 1, nullptr, 1) != pdPASS) scanState = SCAN_FAILED;
}

// ─── For the NETWORK page (11_Network.cpp) ───────────────────────────────────
// GET /api/iplist — the list as text (sorted); header X-Scan: 1 while scanning.
void handleIpList(AsyncWebServerRequest *request){
	if (!listLock || !xSemaphoreTake(listLock, pdMS_TO_TICKS(3000))){ request->send(503, "text/plain", "Busy - try again"); return; }
	std::vector<NetRow> rows;
	std::string last;
	loadList(rows, last);
	xSemaphoreGive(listLock);
	AsyncWebServerResponse* r = request->beginResponse(200, "text/plain; charset=utf-8", String(netFormatList(rows, last).c_str()));
	r->addHeader("Cache-Control", "no-store");
	r->addHeader("X-Scan", (scanState == SCAN_RUNNING || scanRequest) ? "1" : "0");
	request->send(r);
}

// POST /api/ipnotes  d = lines "ip<TAB>user input" — only User input is changed.
void handleIpNotes(AsyncWebServerRequest *request){
	if (!request->hasParam("d", true)){ request->send(400, "text/plain", "Nothing to save"); return; }
	std::string d = request->getParam("d", true)->value().c_str();
	if (!listLock || !xSemaphoreTake(listLock, pdMS_TO_TICKS(3000))){ request->send(200, "text/plain", "Busy - try again"); return; }
	std::vector<NetRow> rows;
	std::string last;
	loadList(rows, last);
	netApplyNotes(rows, d);
	bool ok = saveList(rows, last);
	xSemaphoreGive(listLock);
	request->send(200, "text/plain", ok ? "OK" : "Could not write the file");
}
