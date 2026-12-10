// Where the game is, for our own code: the start screen flag, and the level name the logs show.
#include "../hle.h"

int g_start_screen;  // the start screen is up (no game loaded: its memory isn't read): runtime/ui/launcher.mm

// The current level for logs ([vk] fps line, [slow], texture logs): "-" until Odyssey's stage is read (its
// GameDataHolder's current stage name - not wired up yet).
const char *game_level_name(void) { return "-"; }
