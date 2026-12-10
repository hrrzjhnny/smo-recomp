// User settings (larecomp.ini next to the executable's working directory), edited from the in-game menu.
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

enum { ASPECT_UNLOCKED = 0, ASPECT_ORIGINAL = 1 };
enum { RES_MATCH = 0, /* 1..8 = 1x..8x */ RES_DYNAMIC = 9, RES_Q75 = 10, RES_Q25 = 11, RES_Q50 = 12, RES_X15 = 13 };
// (11 was 67% of the display: larecomp.ini "67%" now loads as RES_Q75)
enum { UPSCALE_BILINEAR = 0, UPSCALE_METALFX = 1 /* macOS */, UPSCALE_FSR1 = 2 /* Windows: AMD FSR 1 */, UPSCALE_XESS = 3 /* Intel XeSS */ };
#ifdef __APPLE__
#define UPSCALE_SHARP UPSCALE_METALFX  // each OS's non-bilinear upscaler (the default)
#else
#define UPSCALE_SHARP UPSCALE_FSR1
#endif
enum { AA_OFF = 0, AA_SMAA = 1 };
// Sharpening (AMD FSR 1's RCAS, runtime/nvn/vulkan/exec.c post_process): Auto = FSR's own after its upscale only
enum { SHARPEN_AUTO = 0, SHARPEN_OFF, SHARPEN_LOW, SHARPEN_MEDIUM, SHARPEN_HIGH, SHARPEN_N };
enum { PROMPTS_AUTO = 0, PROMPTS_NINTENDO = 1, PROMPTS_XBOX = 2, PROMPTS_PLAYSTATION = 3, PROMPTS_KEYBOARD = 4, PROMPTS_STEAMDECK = 5 };  // (keyboard: Pokémon Z-A's font glyphs, runtime/hle/pl.c)
enum { MOUSE_CAM_OFF = 0, MOUSE_CAM_HOLD = 1 /* right button held */, MOUSE_CAM_CAPTURED = 2 /* cursor held by the window */ };
// Which face button confirms in our own menus (runtime/ui/pad_nav.mm); the game's input is never affected
enum { MENU_CONFIRM_GAME = 0, MENU_CONFIRM_CONTROLLER = 1 };
// F1 > Rendering > Compatibility (Vulkan): GPU features some drivers fail with, each Auto / On / Off from the next start;
// the LARECOMP_* variable named in each still wins
enum { GPU_DYN_VERTEX = 0 /* LARECOMP_VK_DYN_VERTEX */, GPU_OVERLAP /* LARECOMP_GPU_OVERLAP */,
       GPU_STRAIGHT /* LARECOMP_SHADER_FLAT */, GPU_XFB_MIRROR /* LARECOMP_VK_XFB_MIRROR */,
       GPU_ROBUST2 /* LARECOMP_VK_ROBUST2 */, GPU_TEX_PREFETCH /* LARECOMP_TEX_PREFETCH */,
       GPU_SHADER_PREP /* LARECOMP_SHADER_PREP */, GPU_PAGES_OUTSIDE /* LARECOMP_VK_PAGES_OUTSIDE */, GPU_COMPAT_N };
// the GPU's PCI vendor (Vulkan: device.c, before any feature is decided; 0: not known) and a feature's state: its
// LARECOMP_* variable, else F1 > Compatibility, else on (robust access 2: off on AMD GPUs, #39)
extern unsigned g_gpu_vendor;
bool gpu_feature_on(int feature, const char *env);
enum { GPU_AUTO = 0, GPU_ON = 1, GPU_OFF = 2 };
enum { TAA_GAME = 0, TAA_FSR2 = 1, TAA_DLAA = 2 };  // (Settings.taa)
// System language served to the game (runtime/services/am.c GetDesiredLanguage, services/hid_set.c GetLanguageCode):
// the game picks its text language from it, as it would from the Switch's own system setting. LANG_AUTO follows the
// host locale ($LC_ALL / $LC_MESSAGES / $LANG); the rest are the codes of the languages the game has text for.
enum { LANG_AUTO = 0, N_LANGUAGES = 12 };
extern const char *const g_language_codes[N_LANGUAGES];  // what the game is told: "ja", "en-US", "es", ...
extern const char *const g_language_names[N_LANGUAGES];  // for the menu ("Auto", "Japanese", ..., "Spanish")

typedef struct {
    int aspect;          // ASPECT_*: unlocked = fill the window (wider/taller views), original = 16:9 with bars
    bool fullscreen;
    int res_mode;        // RES_MATCH, 1..4 (N x the Switch's 1080p), RES_DYNAMIC, RES_Q75/50/25 (share of the display)
    bool res_auto;       // never chosen: the default for this GPU (settings_resolve_defaults); saved as "auto"
    int upscaler;        // UPSCALE_*: how a lower internal resolution reaches the window (MetalFX: macOS, FSR 1 / XeSS: Windows)
    bool upscaler_auto;  // never chosen: the default for this GPU (settings_resolve_defaults); saved as "auto"
    int xess_quality;    // 0 Ultra Perf, 1 Perf, 2 Balanced, 3 Quality, 4 Ultra Quality, 5 Native AA
    int antialias;       // AA_*: anti-aliasing of the game image before it is scaled to the window
    int sharpen;         // SHARPEN_*: sharpening of the image in the window (Vulkan)
    int taa;             // TAA_*: AMD FSR 2's or NVIDIA DLAA's temporal anti-aliasing in place of the game's own
                         // (vulkan/exec.c fsr2_copy, vulkan/dlaa.c)
    int gpu_compat[GPU_COMPAT_N];  // GPU_AUTO / GPU_ON / GPU_OFF per GPU_* feature (Compatibility)
    float volume;        // master volume, 1 = 100%
    bool reverb;         // room reverb effect
    bool movie_audio;
    bool show_fps;
    bool fps60;  // Pokémon Z-A: its frame clock at 1/60 s per frame (runtime/hle/framepace.c)
    bool aniso16;  // Texture filtering High: 16x anisotropic and trilinear on every mipmapped sampler (runtime/nvn/vulkan/textures.c)
    bool hdr;            // HDR output when Windows has the display in HDR mode (vulkan/device.c, exec.c vk_hdr_encode)
    int hdr_peak;        // HDR: the brightest highlights, nits
    int hdr_paper;       // HDR: white in the HUD and menus, and the scene below its highlights, nits ("paper white")
    bool present_fifo;   // Frame pacing Smooth: FIFO presents, each frame shown on its own refresh (vulkan/device.c present_mode)
    int opmode;     // the mode the game is told it runs in (runtime/services/am.c): 0 auto (handheld on a Steam Deck), 1 docked (1080p), 2 handheld (720p)
    bool game_drs;  // Pokémon Z-A: its own dynamic resolution (else always full: runtime/nvn/vulkan/exec.c)
    int gtao;            // ambient occlusion (GTAO): 0 off, 1 low, 2 medium, 3 high (vulkan/exec.c)
    int gtao_strength;   // its strength, percent (25-100; 100 the default look)
    int ssgi;            // indirect light (screen-space GI): 0 off, 1 low, 2 medium, 3 high (vulkan/exec.c ssgi_apply)
    int ssgi_strength;   // its strength, percent (50-300; 100 one physical bounce)
    bool water_ssr;      // water reflections (vulkan/exec.c water_apply)
    int npc_shown;       // Scarlet / Violet: town people shown at once; 0 the game's (12) (hle/npc_shown.c)
    int world_detail;    // Scarlet / Violet: every model's LOD distances times this; 0/1 the game's (hle/npc_detail.c)
    int npc_detail;      // Scarlet / Violet: town people's model detail distances times this; 0/1 the game's (hle/npc_detail.c)
    int pokemon_detail;  // Scarlet / Violet: Pokémon's model detail distances times this; 0/1 the game's (hle/npc_detail.c)
    int water_mode;      // how they are found: 0 screen search, 1 mirrored picture (SSPR), 2 mirrored scene (planar)
    bool water_depth;    // water: deeper is darker and bluer (from its real depth), in the same pass
    bool water_caustics; // water: moving light patterns on the floor under it
    bool water_vivid;    // water: a more turquoise, slightly glowing look (stylized; off: the game's colours)
    bool tex_hd, tex_dump;  // HD texture packs (textures/hd) on; dump the game's textures (textures/dump): vulkan/textures.c
    int shadow_res;    // 1-4: shadow maps drawn at that many times the game's size, from the next start (vulkan/textures.c)
    int shadow_sharp;  // 1-4: the game's shadow filter that many times narrower, up to shadow_res (vulkan/exec.c)
    bool rumble;         // controller vibration from the game (runtime/hle/input.c)
    int rumble_strength; // its intensity, percent (25 / 50 / 75 / 100)
    bool bg_input;       // controllers keep working while the window isn't in front (SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS)
    bool battle_abxy_position;  // while ZL is held, the controller's A/B/X/Y go by position: runtime/hle/input.c
    bool xbox_attack_layout;    // opt-in battle pane presentation overlay; applied on next boot, never remaps input
    int mouse_camera;    // MOUSE_CAM_*: how the mouse turns the camera (runtime/hle/input.c)
    float mouse_sens;    // mouse camera speed, 1 = default
    int rstick_snap;     // degrees: a right stick this close to an axis is put on it (0 = off): runtime/hle/input.c
    float stick_deadzone;  // percent of full tilt: a controller stick nearer the centre reads 0 (runtime/hle/input.c)
    int language;        // LANG_AUTO or an index into g_language_codes: the game's text language
    int prompts;         // PROMPTS_*: button glyphs (auto = follow the controller SDL reports): runtime/nvn/texpatch.c
    int menu_confirm;    // MENU_CONFIRM_*: game layout (right confirms, bottom goes back) or the controller's convention
    bool aspect_asked;   // the start screen's one-time "authentic 16:9 or unlocked?" question was answered
    int video_rec;       // VREC_*: the recommended video settings (settings_video_recommend) - applied, to apply, to offer
    bool menu_tip_seen;  // the start screen's one-time "how to open the menu" note was shown (first PLAY ever)
    bool onedrive_kept;  // the start screen's OneDrive warning (Windows) was answered with Keep here
    bool fps60_lock;  // with fps60: stays at 60 even when this PC can't hold it (slow motion below; runtime/hle/framepace.c)
    int ui_lang;      // UI_LANG_*: the start screen's language (runtime/ui/launcher.mm); auto = the system's
    // mods/ folders (runtime/services/fs.c layers them): '|' between names. order: first wins where two replace the
    // same file (folders not listed come after, by name); off: not loaded. Edited on the start screen's Mods page.
    char mods_order[1024];
    char mods_off[1024];
} Settings;


enum { UI_LANG_AUTO = 0, UI_LANG_EN = 1, UI_LANG_PT = 2 };
// Our own screens (the start screen, the F1 menu) in Portuguese: ui_lang, or for auto the system's language.
// UI_TR("English", "Português") picks the line.
bool settings_ui_portuguese(void);
#define UI_TR(en, pt) (settings_ui_portuguese() ? (pt) : (en))
// name is one of list's '|'-separated entries
bool settings_list_has(const char *list, const char *name);

// Whether mod `name` is on (not in mods_off). (slot: kept for the caller - there is one game)
static inline bool settings_mod_enabled_for(const Settings *s, const char *name, const char *slot) {
    (void)slot;
    if (!s || !name || !*name) return false;
    return !settings_list_has(s->mods_off, name);
}

extern Settings g_settings;

void settings_load(void);
void settings_save(void);
// At device init: the defaults that depend on the GPU. integrated (Vulkan: an integrated GPU; never on macOS): plain
// bilinear upscaling instead of the sharp upscaler, whose pass at the window's size costs as much as the game's frame
// there (UHD 770: FSR 1 + SMAA 8 ms of GPU per frame at 1080p, 20 ms at 4K), and Dynamic resolution instead of Match
// display. A player's own choice is kept. Anti-aliasing is off by default everywhere. LARECOMP_INTEGRATED=0/1 (test):
// treat the GPU as dedicated / integrated.
void settings_resolve_defaults(bool integrated);

// Recommended video settings for this PC (settings.c settings_video_recommend, from the GPU device setup): a profile
// from the GPU (type, video memory, model), the CPU's threads and the RAM, setting the internal resolution, 60 fps and
// texture filtering. larecomp.ini "video_recommended": auto (the release's file: applied at the first start), done
// (applied or declined), none / the key missing (a settings file from before: the start screen offers it once).
enum { VREC_AUTO = 0, VREC_ASK = 1, VREC_DONE = 2 };
enum { VPROF_LIGHT = 0, VPROF_MEDIUM, VPROF_HIGH, VPROF_ULTRA, VPROF_N };
typedef struct {
    bool known;          // computed (the GPU device is set up)
    int profile;         // VPROF_*
    int res_mode;        // RES_*
    bool fps60, aniso16;
    char gpu[96];        // the GPU's name, for the start screen's question
} VideoRec;
extern VideoRec g_video_rec;
const char *video_profile_name(int profile, bool pt);
void settings_video_recommend(unsigned vendor, bool integrated, uint64_t vram, const char *gpu_name);
void settings_video_apply_recommended(void);  // the recommended values into g_settings (not saved)
bool settings_video_matches_recommended(void);
const char *settings_res_name(int res_mode);
extern int g_default_upscaler;  // UPSCALE_*: what the menu shows as the default
extern int g_default_res_mode;  // RES_*: likewise
// An integrated GPU (as settings_resolve_defaults was told): the fixed 1x renders 1280x720 there, what the game itself
// picked on such a GPU (runtime/nvn/output_scale.c)
extern bool g_gpu_integrated;
// The language code to serve the game ("es", "en-US", ...): the setting, or the host locale for LANG_AUTO
const char *settings_language(void);
// That code's name for the menu ("Spanish")
const char *settings_language_name(void);
