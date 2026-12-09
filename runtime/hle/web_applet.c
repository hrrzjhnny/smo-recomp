// Offline web applet (the console's HTML viewer). nn::web::ShowOfflineHtmlPage launches it as a library applet to show
// a manual stored with the game (Super Mario Odyssey's pause menu > Action Guide); our am service has no applets, so
// the game waited forever in nn::applet::CreateLibraryApplet (playtest 3: frozen at the Action Guide). Answered at once
// the way closing the viewer does: exit reason "end button" (0), no last URL. The manual's pages are not shown (they
// live in the title's HtmlDocument content, which the dump's RomFS doesn't have).
#include <string.h>

#include "../hle.h"

// OfflineHtmlPageReturnValue: uint64 exit reason, char last URL[0x1000], uint64 last URL size (0x1010 bytes)
static void closed_at_once(Cpu *c, const char *which) {
    uint64_t out = c->x[0];
    if (out) memset((void *)(uintptr_t)out, 0, 0x1010);
    static int nlog;
    if (nlog++ < 8) LOG("[applet] %s: no web viewer here - answered as closed by the player\n", which);
    c->x[0] = 0;  // (nn::Result success)
}

HLE_FUNC("_ZN2nn3web19ShowOfflineHtmlPageEPNS0_26OfflineHtmlPageReturnValueERKNS0_22ShowOfflineHtmlPageArgE",
         web_show_offline_html_page) { closed_at_once(c, "ShowOfflineHtmlPage"); }
