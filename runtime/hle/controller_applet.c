// Controller support applet ("Connect controllers" screen). On the Switch nn::hid::ShowControllerSupport launches it
// as a library applet; our am service has no applets, so the game waited forever in nn::applet::CreateLibraryApplet
// (Super Mario Odyssey asks at boot, frame 61). Answered at once the way pressing A on that screen does: one player,
// player 1 (the FullKey controller runtime/hle/input.c reports in docked mode).
#include <string.h>

#include "../hle.h"

// ControllerSupportResultInfo: int8 playerCount, 3 bytes padding, NpadIdType selectedId (u32)
static void answer(Cpu *c, const char *which) {
    uint64_t out = c->x[0];
    if (out) {
        memset((void *)(uintptr_t)out, 0, 8);
        *(int8_t *)(uintptr_t)out = 1;
        *(uint32_t *)(uintptr_t)(out + 4) = 0;  // NpadId::No1
    }
    LOG("[applet] %s: answered 1 player, player 1\n", which);
    c->x[0] = 0;
}

HLE_FUNC("_ZN2nn3hid21ShowControllerSupportEPNS0_27ControllerSupportResultInfoERKNS0_20ControllerSupportArgE",
         hid_show_controller_support) { answer(c, "ShowControllerSupport"); }
HLE_FUNC("_ZN2nn3hid6detail25ShowControllerSupportCoreEPNS0_27ControllerSupportResultInfoERKNS0_20ControllerSupportArgERKNS0_6system27ControllerSupportArgPrivateE",
         hid_show_controller_support_core) { answer(c, "ShowControllerSupportCore"); }
