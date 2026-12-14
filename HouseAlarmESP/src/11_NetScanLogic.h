#pragma once

// =============================================================================
// 11_NetScanLogic.h — /IPAddresslist.txt format + merge rules, name packets
// =============================================================================
// No Arduino calls in here: only text and byte handling, used by 11_NetScan.cpp.
//
// File: a heading, one line per IP address (sorted), then the last scan time:
//   IPAddress | Mac address | Name | Detected during last scan | Date and time added | Other | User input
//   192.168.1.1 | 00:11:22:33:44:55 | router | yes | 14 Dec 2026 15:20:11 | Gateway | fibre box
//   Last scan: 14 Dec 2026 15:20:11
// =============================================================================

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <algorithm>
#include <string>
#include <vector>

#define NET_NAME_MAX    48
#define NET_OTHER_MAX  100
#define NET_USER_MAX    60
#define NET_ROWS_MAX   300
#define NET_HEADING    "IPAddress | Mac address | Name | Detected during last scan | Date and time added | Other | User input"
#define NET_LASTSCAN   "Last scan: "

struct NetRow {
	uint32_t    ip = 0;            // a.b.c.d with a in the top byte, so it sorts by address
	std::string mac, name, seen, added, other, user;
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
		for (int k = 0; k < 7 && p <= line.size(); k++){
			size_t e = line.find('|', p);
			if (e == std::string::npos) e = line.size();
			f[k] = netClean(line.substr(p, e - p), k == 5 ? NET_OTHER_MAX : k == 6 ? NET_USER_MAX : NET_NAME_MAX);
			p = e + 1;
		}
		NetRow r;
		r.ip = netParseIp(f[0]);
		if (!r.ip) continue;
		r.mac = f[1]; r.name = f[2]; r.seen = f[3]; r.added = f[4]; r.other = f[5]; r.user = f[6];
		if (NetRow* old = netFind(rows, r.ip)) *old = r;
		else if (rows.size() < NET_ROWS_MAX)   rows.push_back(r);
	}
	netSort(rows);
}

inline std::string netFormatList(const std::vector<NetRow>& rows, const std::string& lastScan){
	std::string s = NET_HEADING "\n";
	for (const NetRow& r : rows)
		s += netIpText(r.ip) + " | " + r.mac + " | " + r.name + " | " + r.seen + " | " + r.added + " | " + r.other + " | " + r.user + "\n";
	s += "\n" NET_LASTSCAN + (lastScan.empty() ? std::string("never") : lastScan) + "\n";
	return s;
}

// Puts a scan into the list.  found: ip, mac, name, other filled in.
//  - new IP: added, with the date.
//  - known IP, nothing changed: only "yes"; the date stays.
//  - known IP, something changed: the new data and date replace the old.
//  - a device (same MAC) that did not tell its name this time keeps the old one.
//  - not found: "no", the rest stays.
// User input always stays.
inline void netMerge(std::vector<NetRow>& rows, const std::vector<NetRow>& found, const std::string& now){
	for (NetRow& r : rows) r.seen = "no";
	for (NetRow n : found){
		n.name  = netClean(n.name, NET_NAME_MAX);
		n.other = netClean(n.other, NET_OTHER_MAX);
		n.seen  = "yes";
		n.added = now;
		NetRow* old = netFind(rows, n.ip);
		if (!old){ if (rows.size() < NET_ROWS_MAX) rows.push_back(n); continue; }
		n.user = old->user;
		if (strcasecmp(n.mac.c_str(), old->mac.c_str()) == 0){
			if (n.name.empty())  n.name  = old->name;
			if (n.other.empty()) n.other = old->other;
			if (n.name == old->name && n.other == old->other) n.added = old->added;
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

// ─── Name questions (UDP) ────────────────────────────────────────────────────
// Reverse DNS question "which name has this IP": same packet for the router's
// DNS (port 53) and for mDNS (port 5353).
inline std::string netPtrQuery(uint16_t id, uint32_t ip){
	const char h[12] = { (char)(id >> 8), (char)id, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0 };
	std::string q(h, 12);
	for (int k = 0; k < 4; k++){
		std::string l = std::to_string((unsigned)(ip >> (8 * k) & 255));
		q += (char)l.size();
		q += l;
	}
	q += (char)7; q += "in-addr";
	q += (char)4; q += "arpa";
	q += '\0';
	const char t[4] = { 0, 12, 0, 1 };   // type PTR, class IN
	q.append(t, 4);
	return q;
}

// Reads a DNS name at pos (follows compression); false = broken packet.
inline bool netDnsName(const uint8_t* d, size_t n, size_t& pos, std::string& out){
	size_t p = pos;
	bool jumped = false;
	int jumps = 0;
	out.clear();
	for (;;){
		if (p >= n) return false;
		uint8_t l = d[p];
		if (l == 0){ if (!jumped) pos = p + 1; return true; }
		if ((l & 0xC0) == 0xC0){
			if (p + 1 >= n || ++jumps > 10) return false;
			if (!jumped) pos = p + 2;
			jumped = true;
			p = (size_t)(l & 0x3F) << 8 | d[p + 1];
			continue;
		}
		if ((l & 0xC0) || p + 1 + l > n || out.size() > 255) return false;
		if (!out.empty()) out += '.';
		out.append((const char*)d + p + 1, l);
		p += 1 + l;
	}
}

// The name in a reverse DNS / mDNS answer, "" = none.  ".local" is left out.
inline std::string netPtrAnswer(const uint8_t* d, size_t n){
	if (n < 12 || !(d[2] & 0x80)) return "";
	unsigned qd = d[4] << 8 | d[5], an = d[6] << 8 | d[7];
	size_t p = 12;
	std::string s;
	for (unsigned i = 0; i < qd; i++){ if (!netDnsName(d, n, p, s)) return ""; p += 4; }
	for (unsigned i = 0; i < an; i++){
		if (!netDnsName(d, n, p, s) || p + 10 > n) return "";
		unsigned type = d[p] << 8 | d[p + 1], len = d[p + 8] << 8 | d[p + 9];
		p += 10;
		if (p + len > n) return "";
		if (type == 12){
			size_t q = p;
			if (!netDnsName(d, n, q, s)) return "";
			if (s.size() > 6 && strcasecmp(s.c_str() + s.size() - 6, ".local") == 0) s.resize(s.size() - 6);
			return netClean(s, NET_NAME_MAX);
		}
		p += len;
	}
	return "";
}

// NetBIOS "node status" question (Windows PCs, NAS, some printers; port 137).
inline std::string netNbQuery(uint16_t id){
	const char h[12] = { (char)(id >> 8), (char)id, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0 };
	std::string q(h, 12);
	q += (char)32; q += "CK"; q.append(30, 'A'); q += '\0';   // the name "*"
	const char t[4] = { 0, 0x21, 0, 1 };
	q.append(t, 4);
	return q;
}

inline bool netNbAnswer(const uint8_t* d, size_t n, std::string& name, std::string& group){
	name.clear(); group.clear();
	if (n < 12 || !(d[2] & 0x80) || (d[6] << 8 | d[7]) < 1) return false;
	size_t p = 12;
	std::string s;
	if (!netDnsName(d, n, p, s) || p + 11 > n || (d[p] << 8 | d[p + 1]) != 0x21) return false;
	unsigned cnt = d[p + 10];
	p += 11;
	for (unsigned i = 0; i < cnt && p + 18 <= n; i++, p += 18){
		if (d[p + 15] != 0) continue;                       // 0 = computer / workgroup name
		std::string t((const char*)d + p, 15);
		for (char& c : t) if ((unsigned char)c >= 0x80) c = '?';
		t = netClean(t, 15);
		std::string& dst = (d[p + 16] & 0x80) ? group : name;
		if (dst.empty()) dst = t;
	}
	return !name.empty();
}

inline void netAddOther(NetRow& r, const std::string& what){
	if (!r.other.empty()) r.other += "; ";
	r.other += what;
}

// Name = the first that answered; a different one goes to Other.
inline void netPutName(NetRow& r, const std::string& n, const char* from){
	if (n.empty() || netParseIp(n)) return;
	if (r.name.empty()){ r.name = n; return; }
	std::string a = r.name.substr(0, r.name.find('.')), b = n.substr(0, n.find('.'));
	if (strcasecmp(a.c_str(), b.c_str()) == 0) return;      // same name, maybe with a domain behind it
	netAddOther(r, std::string(from) + n);
}
