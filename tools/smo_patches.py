"""Super Mario Odyssey's builds (tools/gen.py), apart from Scarlet & Violet's (tools/sv_patches.py), Arceus's
(tools/pla_patches.py), Z-A's (tools/za_patches.py) and Link's Awakening's (tools/patches.py)."""
import struct

# main's build ID (first 16 hex digits) -> version
SMO_BUILDS = {
    'b424be150a8e7d78': '1.3.0',  # Super Mario Odyssey v393216 (1.3.0)
}


def _smo_alloc_fail_log(gen, a):
    # 0x7000951f34 in the game's heap alloc (0x7000951dc0: x0/x21 heap, x1/x20 size, w2/w19 alignment): reached
    # when the heap had no room and the failure callback is about to run (it aborts: 0x700097bfa0, "SDK has been
    # aborted" unless a debugger is attached). Debug aid: logs which heap and how much, then does the original
    # stp x21, x20, [sp, #8].
    w = struct.unpack_from('<I', gen.nso.image, a - gen.base)[0]
    assert w == 0xa900d3f5, hex(w)  # stp x21, x20, [sp, #8]
    return ('{ extern void rt_smo_alloc_fail(uint64_t heap, uint64_t size, int32_t align); '
            'rt_smo_alloc_fail(c->x[21], c->x[20], (int32_t)c->x[19]); '
            'ST64(c->sp + 8, c->x[21]); ST64(c->sp + 16, c->x[20]); }'
            f'  /* {a:#x}: SMO heap alloc failure log */')


def smo_patches(build):
    return {0x7000951f34: _smo_alloc_fail_log}
