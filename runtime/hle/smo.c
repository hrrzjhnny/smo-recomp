// Super Mario Odyssey 1.3.0: host-side helpers called from tools/smo_patches.py's patches.
#include <stdint.h>

#include "../hle.h"

// The game is Odyssey (runtime/main.c, from its build ID). runtime/nvn/vulkan/exec.c freezes its GPU timing counters
// unless dynamic_res = game: its dynamic resolution otherwise thrashed 1600x900 <-> 1440x810 every ~10 frames.
bool g_smo;

// The game's heap alloc found no room (0x7000951f34): which heap, how much. The fields after the heap's start are
// logged raw until the sead::Heap layout is pinned down (its name, size and free-space fields are among them).
void rt_smo_alloc_fail(uint64_t heap, uint64_t size, int32_t align) {
    const uint64_t *h = (const uint64_t *)(uintptr_t)heap;
    LOG("[smo] heap alloc failed: heap %llx size %llx (%.1f MB) align %d\n", (unsigned long long)heap,
        (unsigned long long)size, size / 1048576.0, align);
    for (int i = 0; i < 24; i += 4)
        LOG("[smo]   +%02x: %016llx %016llx %016llx %016llx\n", i * 8, (unsigned long long)h[i],
            (unsigned long long)h[i + 1], (unsigned long long)h[i + 2], (unsigned long long)h[i + 3]);
}
