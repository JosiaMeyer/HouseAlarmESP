#pragma once

// =============================================================================
// 13_Ntfy.h — NTFY.sh Push Notification Parameters & Page Declarations
// =============================================================================
// Same settings, page and MessageNTFY() call as the author's other controllers,
// but no NtfyTask: MessageNTFY() queues the text and MaintainNtfy() (loop)
// sends it as an HTTP POST to http://ntfy.sh/<topic> on an AsyncClient, which
// runs in the async_tcp task the web server already has.  loop() never waits on the network.  Settings live in /NTFY.json.
// =============================================================================

// =============================================================================
// NtfyParams
// =============================================================================
class NtfyParams
{
public:
	NtfyParams();
	~NtfyParams();
	void WriteData();
	void ReadData();

	String NtfyCode           = " ";     // NTFY topic name
	String NtfyPriority       = "urgent"; // alert level on the phone: urgent / high / default / low / min (X-Priority)
	bool   EnableInputNotify  = false;    // demo: alert when the Test Input changes (05_ThisSystem.cpp)
};

// ─── NTFY Page Row Index Constants ───────────────────────────────────────────
#define NTFY_CODE            0   // NTFY topic name
#define NTFY_EN_INPUT        1   // Enable checkbox — demo Test Input changed
#define NTFY_PRIORITY        2   // Alert level (X-Priority) dropdown
#define PAGE_VAR_NTFY        3

#define ID_NTFY            200   // WebSocket IDs of the NTFY page (200+)
#define NTFY_HOST          "ntfy.sh"
#define NTFY_QUEUE          2     // messages waiting while one is being sent
#define NTFY_TIMEOUT_SEC   10     // no reply this long -> connection closed

// ─── Inline Globals ───────────────────────────────────────────────────────────
inline NtfyParams   *NtfyData       = nullptr;
inline PageVar      *NtfyList       = nullptr;
inline String        NtfyStyle      = "";
inline bool          NtfyPageObject = false;
inline volatile bool NtfyTestRequested = false;   // set by /testntfy (async_tcp), handled in loop
