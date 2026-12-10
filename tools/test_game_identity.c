// Game identity (runtime/game_identity.h): Super Mario Odyssey 1.3.0's exefs/main is accepted; the 1.0.0 base game is
// recognised and refused (it needs the 1.3.0 update); any other build is refused with its ID shown. Builds fake NSO
// headers in a scratch folder: tools/test_game_identity.py <empty scratch dir>.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game_identity.h"

static int failures;
#define CHECK(c)                                                                                \
    do {                                                                                        \
        if (!(c)) { fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); failures++; } \
    } while (0)

static const uint8_t SMO_130[8] = {0xb4, 0x24, 0xbe, 0x15, 0x0a, 0x8e, 0x7d, 0x78};
static const uint8_t SMO_100[8] = {0x3c, 0xa1, 0x2d, 0xfa, 0xaf, 0x9c, 0x82, 0xda};
static const uint8_t VIOLET_400[8] = {0x70, 0x9b, 0xfd, 0x66, 0x11, 0x52, 0x98, 0x64};  // (the ancestor's: unknown here)

// A main module: "NSO0", padding, the build ID at 0x40 (len < 0x48: cut short)
static void put_main(const char *path, const uint8_t id[8], size_t len) {
    uint8_t buf[0x80] = {'N', 'S', 'O', '0'};
    memcpy(buf + 0x40, id, 8);
    FILE *f = fopen(path, "wb");
    if (!f) { fprintf(stderr, "can't write %s\n", path); exit(2); }
    fwrite(buf, 1, len, f);
    fclose(f);
}

static void refused(const char *dir, const char *name, const uint8_t id[8], const char *want_desc) {
    char p[1100], desc[160];
    uint8_t got[8];
    snprintf(p, sizeof p, "%s/%s", dir, name);
    put_main(p, id, 0x80);
    CHECK(game_identity_read(p, got) && !memcmp(got, id, 8));
    CHECK(game_identity_supported(got) == NULL);
    game_identity_describe(got, desc, sizeof desc);
    if (strcmp(desc, want_desc)) {
        fprintf(stderr, "FAIL %s: described as \"%s\", want \"%s\"\n", name, desc, want_desc);
        failures++;
    }
}

int main(int argc, char **argv) {
    if (argc != 2) { fprintf(stderr, "usage: %s <scratch dir>\n", argv[0]); return 2; }
    const char *dir = argv[1];
    char p[1100], desc[160], save_root[128];
    uint8_t id[8];

    // Super Mario Odyssey 1.3.0: accepted, saves in save/smo
    snprintf(p, sizeof p, "%s/smo_main", dir);
    put_main(p, SMO_130, 0x80);
    CHECK(game_identity_read(p, id));
    CHECK(game_identity_supported(id) && !strcmp(game_identity_supported(id), "1.3.0"));
    game_identity_describe(id, desc, sizeof desc);
    CHECK(!strcmp(desc, "Super Mario Odyssey 1.3.0"));
    CHECK(!strcmp(game_identity_save_root(game_identity_find(id), save_root, sizeof save_root), "save/smo"));

    // the base game without its update: recognised, refused by name
    refused(dir, "smo100_main", SMO_100, "Super Mario Odyssey 1.0.0 (needs the 1.3.0 update)");

    // anything else (the ancestor's Pokémon Violet, another Odyssey version, a corrupt file): refused, its ID shown
    refused(dir, "violet_main", VIOLET_400, "an unknown build (709bfd6611529864)");
    static const uint8_t other[8] = {0x01, 0x23, 0x45, 0x67, 0x89, 0xab, 0xcd, 0xef};
    refused(dir, "other_main", other, "an unknown build (0123456789abcdef)");
    uint8_t near[8];  // (one bit off 1.3.0's: matched byte for byte, not by prefix)
    memcpy(near, SMO_130, 8), near[7] ^= 1;
    CHECK(game_identity_supported(near) == NULL);

    // no file / too short to hold a build ID: not read (so never accepted)
    snprintf(p, sizeof p, "%s/missing_main", dir);
    CHECK(!game_identity_read(p, id));
    snprintf(p, sizeof p, "%s/short_main", dir);
    put_main(p, SMO_130, 0x44);
    CHECK(!game_identity_read(p, id));

    // exactly one supported entry: Super Mario Odyssey 1.3.0
    int supported = 0;
    for (size_t i = 0; i < sizeof GAME_IDENTITIES / sizeof *GAME_IDENTITIES; i++)
        if (GAME_IDENTITIES[i].supported) {
            supported++;
            CHECK(!memcmp(GAME_IDENTITIES[i].id, SMO_130, 8));
        }
    CHECK(supported == 1);

    if (failures) { fprintf(stderr, "%d check(s) failed\n", failures); return 1; }
    printf("all checks passed\n");
    return 0;
}
