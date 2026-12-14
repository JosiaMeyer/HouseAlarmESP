#pragma once

// =============================================================================
// 12_SettingsHelp.h — the "?" help next to each row on SETTINGS
// =============================================================================
// Key = the SET_ row number in 12_Settings.h ("log", "search" = the switches above the table).
// A tap on "?" shows / hides the text (works on phones, unlike a hover tip).
// Keep each text short.  SETHELP_BASE = ID_SETTINGS, written by handleSettings.
// Host test:  node tests/settingshelp_test.js
// =============================================================================

static const char settingsHelpScript[] PROGMEM = R"=====(<script>
(function(){
var H={
0:'The title shown at the top of every page.',
log:'On: events (restarts, changes, faults) are written to the General Log.',
search:'On: scans now and once every night after midnight. The devices found are listed on NETWORK.',
3:'Restarts the device every day at this time. Tick the box to switch it on.',
4:'Shows memory and task details on ABOUT, for fault finding.',
5:'Your local time zone. The log and reports are kept in local time.',
6:'Shows how to upload firmware from a PC, on ABOUT.',
7:'The Test Input (GPIO 4) must be steady this long before a change counts.'
};
Object.keys(H).forEach(function(k){
	var label=document.getElementById('L'+(isNaN(k)?k:SETHELP_BASE+Number(k)));
	if(!label)return;
	var b=document.createElement('button'),d=document.createElement('div');
	b.type='button';b.textContent='?';b.title='Help';
	b.style.cssText='margin-left:6px;width:18px;height:18px;padding:0;border:1px solid currentColor;border-radius:50%;background:none;color:inherit;font-size:11px;line-height:1;cursor:pointer';
	d.textContent=H[k];
	d.style.cssText='font-size:11px;font-weight:normal;letter-spacing:normal;opacity:.8;padding:3px 0;white-space:pre-line';
	d.style.display='none';
	b.onclick=function(){d.style.display=d.style.display==='none'?'block':'none';};
	label.parentNode.appendChild(b);label.parentNode.appendChild(d);
});
})();
</script>)=====";
