// Wide windows: the HUD stays 16:9. The game draws its scene and HUD for 16:9; the renderer reshapes the scene to the
// window (runtime/nvn/output_scale.c, Video tab "Aspect ratio"), and the layout library's panes and text drawn into a
// reshaped target go in a centred 16:9 box instead of stretching (runtime/nvn/vulkan/exec.c draw_). From the old
// widescreen.c, whose camera patches were Link's Awakening's.
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "../hle.h"


// Untextured quads drawn with a full-screen viewport are taken for fades and flashes and fill the window
// (runtime/nvn/renderer.m), but a layout pane draws that way too, whatever its size: the speaker-less message box's
// dark band (622x46 behind the rounded box, "Wow! This looks pretty heavy!...") came out stretched to the window's
// width, two dark bars beside the box at 32:9 (user 2026-10-20). A layout (ui2d) draw's vertex uniforms hold the
// projection (floats 0-15), the pane's model-view rows (16-27) and its rect (132-135: width, height, left, top; y up):
// true when they describe a pane that doesn't cover the screen (such a draw stays in the 16:9 box).
static bool ui_pane_ortho(const float *u, uint64_t size) {
    if (!u || size != 560) return false;
    if (u[15] != 1 || u[12] != 0 || u[13] != 0 || !(u[0] > 0) || u[5] == 0) return false;  // (orthographic projection)
    float w = u[132], h = u[133];
    return w > 0 && h > 0 && w < 1e5f && h < 1e5f;
}

bool widescreen_ui_pane_partial(const float *u, uint64_t size) {
    if (!ui_pane_ortho(u, size)) return false;
    float w = u[132], h = u[133], l = u[134], t = u[135];
    float lo[2] = {1e9f, 1e9f}, hi[2] = {-1e9f, -1e9f};
    for (int i = 0; i < 4; i++) {
        float x = l + (i & 1 ? w : 0), y = t - (i & 2 ? h : 0);
        float X = u[16] * x + u[17] * y + u[19], Y = u[20] * x + u[21] * y + u[23], Z = u[24] * x + u[25] * y + u[27];
        float n[2] = {u[0] * X + u[1] * Y + u[2] * Z + u[3], u[4] * X + u[5] * Y + u[6] * Z + u[7]};
        for (int k = 0; k < 2; k++) lo[k] = fminf(lo[k], n[k]), hi[k] = fmaxf(hi[k], n[k]);
    }
    return lo[0] > -0.99f || hi[0] < 0.99f || lo[1] > -0.99f || hi[1] < 0.99f;
}

// Pokémon Scarlet & Violet (like Legends: Arceus) draws its HUD (ui2d layout panes, 560-byte UBOs) and font text
// (128-byte UBOs) into a 1920x1080 intermediate composite target that the renderer reshaped like the scene:
// non-fullscreen panes and 16:9-scaled text are boxed into a centred 16:9 viewport so circular/square UI (minimap,
// icons) and text keep their aspect ratio while full-screen panes (fades, reshaped effects) still fill the window.
// Fullscreen panes sampling a static 16:9 artwork texture (e.g. Title Screen, DLC promo art) are also boxed so
// they keep 16:9 proportions instead of stretching horizontally. LARECOMP_WIDE_UI_BOX=0 disables this boxing.
static bool ui_box_enabled(void) {
    static int on = -1;
    if (on < 0) on = !ENV("LARECOMP_WIDE_UI_BOX") || atoi(ENV("LARECOMP_WIDE_UI_BOX")) != 0;
    return on;
}
static bool ui_text_draw(const float *u, uint64_t size) {
    if (!u || size != 128) return false;
    if (u[12] != 0 || u[13] != 0 || u[14] != 0 || u[15] != 1) return false;
    if (u[2] != 0 || u[6] != 0 || u[8] != 0 || u[9] != 0) return false;
    float vx_x = 960.0f * u[0], vx_y = 540.0f * u[4];
    float vy_x = 960.0f * u[1], vy_y = 540.0f * u[5];
    float lx = hypotf(vx_x, vx_y), ly = hypotf(vy_x, vy_y);
    if (!isfinite(lx) || !isfinite(ly) || !(lx > 0.05f && lx < 20.0f)) return false;
    if (fabsf(lx - ly) >= 1e-3f * lx) return false;
    float dot = vx_x * vy_x + vx_y * vy_y;
    return isfinite(dot) && fabsf(dot) < 1e-3f * lx * ly;
}
static bool ui_static_16_9_tex(int ntex, const float (*tex_sc)[2], const uint32_t (*tex_wh)[2],
                               const bool *tex_gpu) {
    if (ntex <= 0 || !tex_sc || !tex_wh) return false;
    for (int i = 0; i < ntex; i++) {
        // GPU-owned textures (rendered or copied on the GPU, e.g. cutscene transition snapshots) hold
        // scene-aspect content rather than static 16:9 UI artwork, even when sized 1920x1080.
        if (tex_gpu && tex_gpu[i]) return false;
        float sx = tex_sc[i][0], sy = tex_sc[i][1];
        if (!(sx > 0) || !(sy > 0) || fabsf(sx - sy) > 0.01f * sy) return false;
    }
    uint32_t w = tex_wh[0][0], h = tex_wh[0][1];
    if (w < 640 || h < 360) return false;
    return fabsf((float)w * 9.0f - (float)h * 16.0f) <= 0.02f * (float)h * 16.0f;
}
bool widescreen_ui_boxed(const float *u, uint64_t size) {
    return ui_box_enabled() && (widescreen_ui_pane_partial(u, size) || ui_text_draw(u, size));
}
bool widescreen_ui_boxed_draw(const float *u, uint64_t size, int ntex,
                              const float (*tex_sc)[2], const uint32_t (*tex_wh)[2],
                              const bool *tex_gpu) {
    return ui_box_enabled() &&
           (widescreen_ui_pane_partial(u, size) || ui_text_draw(u, size) ||
            (ui_pane_ortho(u, size) && ui_static_16_9_tex(ntex, tex_sc, tex_wh, tex_gpu)));
}
