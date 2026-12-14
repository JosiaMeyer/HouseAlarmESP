#pragma once

// =============================================================================
// 03_FilesHelp.h — the "?" help behind each file name on FILES
// =============================================================================
// fileHelp(name) gives the HTML put after the name in the file list: a "?"
// button and a hidden explanation.  A tap shows / hides it.  Keys are the file
// names without "/".  /WiFiConfig.json is never listed, so it has no text.
// Host test:  node tests/fileshelp_test.js
// =============================================================================

static const char filesHelpScript[] PROGMEM = R"=====(<script>
var FILEHELP={
'AllParams.json':'Your SETTINGS.\nDelete: after a restart the settings can return to the factory values. Download a copy before changing anything.',
'About.json':'Notes which firmware build is installed.\nDelete: harmless, it is made again after a restart.',
'FormatComplete.txt':'Marks that the file system is ready.\nWARNING: if you delete it, ALL files (settings, logs) are erased at the next restart.',
'GeneralLog.txt':'The General Log: restarts, changes and faults with date and time. Only the newest lines are kept.\nDelete: clears the log.',
'IPAddresslist.txt':'Devices found on your network, shown on NETWORK.\nDelete: the list and everything you typed under User input are lost.',
'NTFY.json':'Your NTFY phone message settings.\nDelete: the message settings are lost after a restart.',
'VersionHistory.txt':'Every firmware version and what changed in it.\nDelete: harmless, it is written again after the next update.',
'WiFiRemoved.txt':'Built-in WiFi networks you deleted on SETTINGS, so they are not added again.\nDelete: those networks come back after a restart.',
'WiFiDefault.json':'Old file with the last used WiFi network, from earlier firmware.',
'temp.txt':'A working file used while a log is shortened.\nSafe to delete.'
};
function fileHelp(n){
	var t=Object.prototype.hasOwnProperty.call(FILEHELP,n)?FILEHELP[n]:'Not a file made by this device, for example one you uploaded.';
	return '<button type="button" title="Help" onclick="var d=this.nextSibling;d.style.display=d.style.display===\'none\'?\'block\':\'none\'" '
		+'style="margin-left:6px;width:18px;height:18px;padding:0;border:1px solid currentColor;border-radius:50%;background:none;color:inherit;font-size:11px;line-height:1;cursor:pointer">?</button>'
		+'<div style="display:none;font-family:sans-serif;font-size:11px;opacity:.8;padding:3px 0;white-space:pre-line;word-break:normal">'+t+'</div>';
}
</script>)=====";
