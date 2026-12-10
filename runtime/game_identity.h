// Which game a set of game files is, from its exefs/main build ID (the NSO header's first 8 bytes at 0x40), and
// whether SMO-Recomp runs it. Header-only (C and C++: runtime/ui/launcher.mm, runtime/main.c, tools/test_game_identity.c).
//
// SMO-Recomp runs one game and one build: Super Mario Odyssey 1.3.0 (base game + update v393216). The 1.0.0 base
// game is recognised so the start screen can say the update is missing instead of "unknown build"; anything else is
// refused as an unknown build. One "slot", "smo": game files in extracted/ (or games/smo/), saves in save/smo/save_0.
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

typedef struct {
    uint8_t id[8];
    const char *game;        // for messages: "Super Mario Odyssey"
    const char *version;     // "1.3.0"
    bool supported;          // SMO-Recomp sets it up and compiles it
    const char *save_subdir; // under save/: "smo"
    const char *slot;        // "smo" for the supported build, NULL otherwise
} GameIdentity;

#define GAME_SLOT "smo"  // the one game slot

static const GameIdentity GAME_IDENTITIES[] = {
    // Super Mario Odyssey 1.3.0 (update v393216; title 0100000000010000)
    {{0xb4, 0x24, 0xbe, 0x15, 0x0a, 0x8e, 0x7d, 0x78}, "Super Mario Odyssey", "1.3.0", true, "smo", GAME_SLOT},
    // Super Mario Odyssey 1.0.0 (the base game without its update): recognised only - it needs the 1.3.0 update
    {{0x3c, 0xa1, 0x2d, 0xfa, 0xaf, 0x9c, 0x82, 0xda}, "Super Mario Odyssey", "1.0.0 (needs the 1.3.0 update)", false, NULL, NULL},
};

// Other recomps' games (by their build IDs): never SMO-Recomp's to run, and never its to delete - the data root is
// only ever such an app's folder by mistake (LARECOMP_DATA_ROOT, a data_root.txt, or started from inside it: dev
// mode), and setting up or "Delete the game files" there would wipe that app's files (runtime/paths.c
// rt_game_files_foreign). Not in GAME_IDENTITIES: the start screen calls them an unknown build like any other.
static const GameIdentity FOREIGN_GAME_IDENTITIES[] = {
    {{0x70, 0x9b, 0xfd, 0x66, 0x11, 0x52, 0x98, 0x64}, "Pok\xc3\xa9mon Violet", "4.0.0", false, NULL, NULL},
    {{0x42, 0x1c, 0x54, 0x11, 0xb4, 0x87, 0xeb, 0x4d}, "Pok\xc3\xa9mon Scarlet", "4.0.0", false, NULL, NULL},
    {{0xae, 0xe8, 0xf1, 0x50, 0xdd, 0xa1, 0xb5, 0xa8}, "Pok\xc3\xa9mon Legends: Arceus", "1.1.1", false, NULL, NULL},
    {{0x72, 0x22, 0xe1, 0x3e, 0xcf, 0x6a, 0xdb, 0x32}, "Pok\xc3\xa9mon Legends: Z-A", "1.0.0", false, NULL, NULL},
    {{0x8a, 0x1c, 0x86, 0xc4, 0x37, 0x39, 0x4b, 0x69}, "Pok\xc3\xa9mon Legends: Z-A", "2.0.0", false, NULL, NULL},
    {{0xb1, 0xf1, 0x2f, 0xd9, 0x19, 0xea, 0xe8, 0x6a}, "Pok\xc3\xa9mon Legends: Z-A", "2.0.2", false, NULL, NULL},
    {{0xae, 0x16, 0xf7, 0x1e, 0x00, 0x2a, 0xf8, 0xcb}, "The Legend of Zelda: Link's Awakening", "1.0.0", false, NULL, NULL},
};
static inline const GameIdentity *game_identity_foreign(const uint8_t id[8]) {
    for (size_t i = 0; i < sizeof FOREIGN_GAME_IDENTITIES / sizeof *FOREIGN_GAME_IDENTITIES; i++)
        if (!memcmp(id, FOREIGN_GAME_IDENTITIES[i].id, 8)) return &FOREIGN_GAME_IDENTITIES[i];
    return NULL;
}

// The known build an ID is (supported or not); NULL = unknown
static inline const GameIdentity *game_identity_find(const uint8_t id[8]) {
    for (size_t i = 0; i < sizeof GAME_IDENTITIES / sizeof *GAME_IDENTITIES; i++)
        if (!memcmp(id, GAME_IDENTITIES[i].id, 8)) return &GAME_IDENTITIES[i];
    return NULL;
}

// The version string of a build SMO-Recomp runs; NULL = anything else (another game, another version, unknown)
static inline const char *game_identity_supported(const uint8_t id[8]) {
    const GameIdentity *g = game_identity_find(id);
    return g && g->supported ? g->version : NULL;
}

// The build ID of a main module (false: no such file, or too short to be one)
static inline bool game_identity_read(const char *main_path, uint8_t id[8]) {
    FILE *f = fopen(main_path, "rb");
    if (!f) return false;
    memset(id, 0, 8);
    bool ok = fseek(f, 0x40, SEEK_SET) == 0 && fread(id, 1, 8, f) == 8;
    fclose(f);
    return ok;
}

// What a refused build is, for the start screen: "Super Mario Odyssey 1.0.0 (needs the 1.3.0 update)" or
// "an unknown build (aee8f150...)"
static inline void game_identity_describe(const uint8_t id[8], char *out, size_t n) {
    const GameIdentity *g = game_identity_find(id);
    if (g) snprintf(out, n, "%s %s", g->game, g->version);
    else snprintf(out, n, "an unknown build (%02x%02x%02x%02x%02x%02x%02x%02x)", id[0], id[1], id[2], id[3], id[4],
                  id[5], id[6], id[7]);
}

// Save root relative to <data root>: "save/smo".
static inline const char *game_identity_save_root(const GameIdentity *g, char *out, size_t n) {
    (void)g;
    snprintf(out, n, "save/%s", GAME_SLOT);
    return out;
}

// The supported GameIdentity for a game directory (<game_dir>/exefs/main); NULL if missing or unsupported.
static inline const GameIdentity *game_identity_for_dir(const char *game_dir) {
    char main_path[1100];
    uint8_t id[8];
    if (!game_dir || !*game_dir) return NULL;
    snprintf(main_path, sizeof main_path, "%s/exefs/main", game_dir);
    if (!game_identity_read(main_path, id)) return NULL;
    const GameIdentity *g = game_identity_find(id);
    return (g && g->supported) ? g : NULL;
}

static inline bool game_identity_dir_exists(const char *p) {
    struct stat sb;
    return stat(p, &sb) == 0 && (sb.st_mode & S_IFMT) == S_IFDIR;
}

// The game directory relative to <data root>: games/smo when that folder exists, else extracted/. (slot: ignored -
// there is one game)
static inline const char *game_identity_resolve_dir(const char *slot, char *out, size_t n) {
    (void)slot;
    snprintf(out, n, "%s", game_identity_dir_exists("games/" GAME_SLOT) ? "games/" GAME_SLOT : "extracted");
    return out;
}

// The active game slot: always "smo" (the arguments are kept for the callers).
static inline const char *game_identity_active_slot(int active_game_setting, const char *cli_slot) {
    (void)active_game_setting, (void)cli_slot;
    return GAME_SLOT;
}
