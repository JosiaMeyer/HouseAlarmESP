#pragma once

// =============================================================================
// 11_NetScanLogic.h — /IPAddresslist.txt format + merge rules
// =============================================================================
// No Arduino calls in here: only text and byte handling, used by 11_NetScan.cpp.
//
// File: a heading, one line per IP address (sorted), then the last scan time:
//   IPAddress | Mac address | Detected during last scan | Date and time added | Other | User input
//   192.168.1.1 | 00:11:22:33:44:55 | yes | 14 Dec 2026 15:20:11 | Gateway | fibre box
//   Last scan: 14 Dec 2026 15:20:11
// =============================================================================

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <algorithm>
#include <string>
#include <vector>

#define NET_FIELD_MAX   48
#define NET_OTHER_MAX  100
#define NET_USER_MAX    60
#define NET_ROWS_MAX   300
#define NET_HEADING    "IPAddress | Mac address | Detected during last scan | Date and time added | Other | User input"
#define NET_LASTSCAN   "Last scan: "

struct NetRow {
	uint32_t    ip = 0;            // a.b.c.d with a in the top byte, so it sorts by address
	std::string mac, seen, added, other, user;
};

inline std::string netIpText(uint32_t ip){
	char b[16];
	snprintf(b, sizeof(b), "%u.%u.%u.%u", (unsigned)(ip >> 24), (unsigned)(ip >> 16 & 255), (unsigned)(ip >> 8 & 255), (unsigned)(ip & 255));
	return b;
}

// 0 = not an IP address
inline uint32_t netParseIp(const std::string& s){
	unsigned a, b, c, d; char rest;
	if (sscanf(s.c_str(), "%3u.%3u.%3u.%3u%c", &a, &b, &c, &d, &rest) != 4) return 0;
	if (a > 255 || b > 255 || c > 255 || d > 255) return 0;
	return (uint32_t)a << 24 | (uint32_t)b << 16 | (uint32_t)c << 8 | d;
}

// Safe for one column: no '|' or control characters, trimmed, cut between
// UTF-8 characters.
inline std::string netClean(const std::string& in, size_t maxLen){
	std::string s;
	for (unsigned char c : in) s += c == '|' ? '/' : (c < 32 || c == 127) ? ' ' : (char)c;
	if (s.size() > maxLen){
		size_t n = maxLen;
		while (n > 0 && ((unsigned char)s[n] & 0xC0) == 0x80) n--;
		s.resize(n);
	}
	size_t a = s.find_first_not_of(' ');
	if (a == std::string::npos) return "";
	return s.substr(a, s.find_last_not_of(' ') - a + 1);
}

inline void netSort(std::vector<NetRow>& rows){
	std::sort(rows.begin(), rows.end(), [](const NetRow& a, const NetRow& b){ return a.ip < b.ip; });
}

inline NetRow* netFind(std::vector<NetRow>& rows, uint32_t ip){
	for (NetRow& r : rows) if (r.ip == ip) return &r;
	return nullptr;
}

// Duplicate IP addresses in the text: the later line wins.
inline void netParseList(const std::string& text, std::vector<NetRow>& rows, std::string& lastScan){
	rows.clear(); lastScan.clear();
	size_t at = 0;
	while (at < text.size()){
		size_t nl = text.find('\n', at);
		if (nl == std::string::npos) nl = text.size();
		std::string line = text.substr(at, nl - at);
		at = nl + 1;
		if (line.compare(0, strlen(NET_LASTSCAN), NET_LASTSCAN) == 0){
			lastScan = netClean(line.substr(strlen(NET_LASTSCAN)), 24);
			continue;
		}
		std::string f[7];
		size_t p = 0;
		int cols = 0;
		for (int k = 0; k < 7 && p <= line.size(); k++, cols++){
			size_t e = line.find('|', p);
			if (e == std::string::npos) e = line.size();
			f[k] = line.substr(p, e - p);
			p = e + 1;
		}
		// 7 columns = a file from before the Name column was removed: skip Name.
		int o = cols == 7 ? 1 : 0;
		NetRow r;
		r.ip = netParseIp(netClean(f[0], 15));
		if (!r.ip) continue;
		r.mac   = netClean(f[1], NET_FIELD_MAX);
		r.seen  = netClean(f[2 + o], NET_FIELD_MAX);
		r.added = netClean(f[3 + o], NET_FIELD_MAX);
		r.other = netClean(f[4 + o], NET_OTHER_MAX);
		r.user  = netClean(f[5 + o], NET_USER_MAX);
		if (NetRow* old = netFind(rows, r.ip)) *old = r;
		else if (rows.size() < NET_ROWS_MAX)   rows.push_back(r);
	}
	netSort(rows);
}

inline std::string netFormatList(const std::vector<NetRow>& rows, const std::string& lastScan){
	std::string s = NET_HEADING "\n";
	for (const NetRow& r : rows)
		s += netIpText(r.ip) + " | " + r.mac + " | " + r.seen + " | " + r.added + " | " + r.other + " | " + r.user + "\n";
	s += "\n" NET_LASTSCAN + (lastScan.empty() ? std::string("never") : lastScan) + "\n";
	return s;
}

// Puts a scan into the list.  found: ip, mac, other filled in.
//  - new IP: added, with the date.
//  - known IP, nothing changed: only "yes"; the date stays.
//  - known IP, something changed: the new data and date replace the old.
//  - not found: "no", the rest stays.
// User input always stays.
inline void netMerge(std::vector<NetRow>& rows, const std::vector<NetRow>& found, const std::string& now){
	for (NetRow& r : rows) r.seen = "no";
	for (NetRow n : found){
		n.other = netClean(n.other, NET_OTHER_MAX);
		n.seen  = "yes";
		n.added = now;
		NetRow* old = netFind(rows, n.ip);
		if (!old){ if (rows.size() < NET_ROWS_MAX) rows.push_back(n); continue; }
		n.user = old->user;
		if (strcasecmp(n.mac.c_str(), old->mac.c_str()) == 0){
			if (n.other == old->other) n.added = old->added;
		}
		*old = n;
	}
	netSort(rows);
}

// Lines "ip<TAB>text" from the NETWORK page: sets User input, nothing else.
inline void netApplyNotes(std::vector<NetRow>& rows, const std::string& d){
	size_t at = 0;
	while (at < d.size()){
		size_t nl = d.find('\n', at);
		if (nl == std::string::npos) nl = d.size();
		std::string line = d.substr(at, nl - at);
		at = nl + 1;
		size_t tab = line.find('\t');
		if (tab == std::string::npos) continue;
		uint32_t ip = netParseIp(line.substr(0, tab));
		NetRow* r = ip ? netFind(rows, ip) : nullptr;
		if (r) r->user = netClean(line.substr(tab + 1), NET_USER_MAX);
	}
}
