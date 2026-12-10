// RenderDoc captures on request (LARECOMP_RDOC_FRAME, see device.c present_hooks): kept out of device.c for windows.h
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "nvn.h"
#include "../rt.h"

#ifdef _WIN32
#include <windows.h>
#include "renderdoc_app.h"
void rdoc_frame(uint64_t frame) {
    static int state;  // 0: not looked at, 1: on, 2: off
    static RENDERDOC_API_1_4_1 *api;
    static long at, n, every;
    if (state == 2) return;
    if (!state) {
        state = 2;
        const char *e = getenv("LARECOMP_RDOC_FRAME");
        HMODULE m = e ? GetModuleHandleA("renderdoc.dll") : NULL;
        if (!e) return;
        if (!m) { LOG("[rdoc] LARECOMP_RDOC_FRAME set but RenderDoc is not loaded (start under renderdoccmd)\n"); return; }
        pRENDERDOC_GetAPI get = (pRENDERDOC_GetAPI)(void *)GetProcAddress(m, "RENDERDOC_GetAPI");
        if (!get || !get(eRENDERDOC_API_Version_1_4_1, (void **)&api) || !api) { LOG("[rdoc] no RenderDoc API\n"); return; }
        at = atol(e);
        const char *c = strchr(e, ',');
        n = c ? atol(c + 1) : 1;
        every = getenv("LARECOMP_RDOC_EVERY") ? atol(getenv("LARECOMP_RDOC_EVERY")) : 1;
        if (every < 1) every = 1;
        mkdir("build/rdoc", 0755);
        api->SetCaptureFilePathTemplate("build/rdoc/smo");
        api->MaskOverlayBits(0, 0);
        LOG("[rdoc] RenderDoc loaded: capturing %ld frame(s) from frame %ld, %ld apart\n", n, at, every);
        state = 1;
    }
    if ((long)frame >= at && ((long)frame - at) % every == 0 && ((long)frame - at) / every < n) {
        api->TriggerCapture();
        LOG("[rdoc] capture triggered at frame %llu\n", (unsigned long long)frame);
    }
}
#else
void rdoc_frame(uint64_t frame) { (void)frame; }
#endif

