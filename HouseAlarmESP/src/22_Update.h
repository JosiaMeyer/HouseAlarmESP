#pragma once

// =============================================================================
// 22_Update.h — Firmware update from GitHub (ABOUT)
// =============================================================================
// ABOUT page, "FIRMWARE UPDATE":
//
//   CHECK FOR UPDATE  reads FW_UPDATE_URL "version.json" from GitHub Pages:
//                     {"version":"0.1.0","bin":"firmware/housealarmesp.bin","notes":"..."}
//   INSTALL           downloads that .bin into the spare OTA slot and restarts.
//   (Uploading a .bin from a PC / phone — POST /update — was removed in 1.12.1:
//   firmware only comes from GitHub, or from a PC with PlatformIO / USB.)
//
// INSTALL writes the NEW firmware into the spare app partition (2 x 1.5 MB,
// partitions_ota.csv); the device only switches to it when the whole image
// arrived and verified.  A broken download / wrong file leaves the running
// firmware untouched.  Settings and logs (SPIFFS) are never touched.
// A file must be an image for FW_CHIP_ID AND contain
// FW_MARKER, so firmware of another project is refused.
//
// HTTPS: only the roots in GH_ROOT_CERTS are trusted (Let's Encrypt ISRG X1/X2
// for github.io, DigiCert G2 + USERTrust as spares) — the certificate IS
// checked.  The clock must be set (NTP).  mbedTLS buffers go to PSRAM while
// downloading if the board has it (else internal heap, ESP32 DevKit).
//
// The GitHub check / install run in loop() and BLOCK it (HTTPClient) — the
// one accepted exception to "no blocking network calls": started by hand,
// takes ~20-60 s, inputs are not handled in that time.  The watchdog is fed.
// =============================================================================

	// FW_UPDATE_URL, FW_BIN_DEFAULT, FW_MARKER, FW_CHIP_ID: PROJECT IDENTITY in 01_Main.h

	inline String FwLatest   = "-";     // version on GitHub (after CHECK)
	inline String FwBinPath  = "";      // "firmware/housealarmesp.bin" from version.json
	inline String FwNotes    = "";
	inline String FwStatus   = "-";     // shown live on ABOUT
	inline volatile bool FwBusy = false;
	inline String PrevFwVersion = "";   // version before this one (/About.json "prevFw"), "" = not known  // an update (GitHub or upload) is running
