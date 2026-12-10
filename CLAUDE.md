# SMO-Recomp: notes for Claude

A static-recompilation PC port of Super Mario Odyssey 1.3.0. It is a fork of PokeV-Recomp, which descends from
PokeZ-ARecomp and LAS Recomp (*Link's Awakening*, by Peiikai). The game's ARM64 code is turned into C ahead of time;
the runtime re-implements the Switch's OS and its GPU (NVN -> Vulkan). Supported game version: 1.3.0 only
(`runtime/game_identity.h`). Development branch: `smo`.

Machine-specific paths (game files, install folder) are in `CLAUDE.local.md` when present.

## Where things are

- `tools/gen.py`, `lifter.py`, `analyze.py`, `simd_c.py`, `flagfuse.py`, `regpromote.py`, `smo_patches.py`: the
  generator, which turns ARM64 into C. Players' machines run it from the start screen (`runtime/gamebuild.c`).
  `flagfuse.py` fuses a compare with its branch when nothing else reads the flags. `regpromote.py` keeps x19..x28 in C
  locals, written back only at exits. (`tools/passes.py` is a log summarizer, not part of the generator.)
- Dev rebuild of the game code: `make gen` (writes `$(GEN)/main`, `sdk`, `subsdk0` from `extracted/exefs`), then
  `make GEN=<dir> ... all`. A full compile of the game code takes ~20 min.
- `runtime/hle/smo.c`: Odyssey-specific hooks (dynamic resolution, workarounds).
- `runtime/kernel.c`: threads, mutexes and condvars, the address arbiter, the memory map, SVCs.
- `runtime/services/fs.c`: the RomFS, the mod layers (`mods/<name>/romfs`) and the save files (`save/smo/`).
- `runtime/nvn/rqueue.c`: the render thread. `nvnQueueSubmitCommands` queues the call's lists (one item:
  `rq_submit_lists`) and returns; the render thread translates them. Fences are item numbers.
- `runtime/nvn/vulkan/exec.c`: command-list translation, per draw: pipeline key (with a memo), descriptor sets (reused
  while their contents repeat), uniforms. Also GMEM_FAST (compute-buffer copies with a merge copy-back,
  `gfast_merge.comp`), the vertex cache, page-write tracking and the guest window import (`gwin`).
- `runtime/nvn/vulkan/record.c`: the recorder thread. Every `vkCmd*` / descriptor / queue call goes through a `rec_*`
  wrapper. Never call `vkCmd*` directly from translation code (a race with the recorder).
- `runtime/nvn/vulkan/textures.c`: texture upload and change checks. Unpacking (deswizzle) is queued and done on a
  few threads just before the submission (`vk_tex_unpack_finish`, `LARECOMP_TEX_UNPACK_THREADS`). Textures are
  uploaded when the game registers them (`backend_prefetch_texture`; `LARECOMP_TEX_PREFETCH=0` off).
- `runtime/nvn/shader_prep.c` / `shader_seen.c`: shader preparation from what earlier runs built
  (`cache/shader_seen.txt`, `cache/shader_code.bin`: the player's own data, never shipped), at GPU device setup
  (`LARECOMP_SHADER_PREP=0` off).
- `runtime/crash_explain.c`: the crash dialog's plain-language explanation.
- `runtime/nvn/vulkan/device.c`: present, `[mem]` and `[scale]` log lines, screenshots.
- `runtime/nvn/maxwell/translate.c`: Maxwell shader -> GLSL/MSL.
- `runtime/ui/launcher.mm`: the start screen (game-file setup, save import, update check).
- `runtime/ui/menu.mm`: the F1 settings menu. Rows for features that don't work in Odyssey yet (render scale, shadow
  resolution, FSR 2 / DLAA) are hidden behind `SMO_UNSUPPORTED_ROWS`, and `settings_resolve_defaults` holds their
  settings off.
- Inherited from LAS Recomp and not used by Odyssey: the *Link's Awakening* address tables (`runtime/game_addresses/`,
  `GA()`) and `tools/patches.py`. `main.c`, `pace.c`, `exec.c` and `game_release.cpp` still reference them; removing
  them is pending.
- `tools/dev/`: build, release, scripted-run, log-watching and profiling scripts.

## Building (Windows, Git Bash)

One-time setup: `tools/setup_windows.ps1` (MSYS2 UCRT64 toolchain). Then:

    (export PATH="/c/msys64/ucrt64/bin:/c/msys64/usr/bin:$PATH"; make -j"$(nproc)" GEN=../gen B=build/smo all)

- Keep the PATH change in a subshell: an exported MSYS PATH breaks `cmd` in later commands.
- `APP` (default `smo`) is the program's name. `lasgame.dll` imports the runtime from it by that name, so never rename
  the exe by hand. Release builds pass `APP=SMO-Recomp`.
- **`GAMELIB_ID`** (Makefile) hashes the generator sources, `cpu.h`, `simd*.h`, `gamelib.h`, `hle_symbols.txt` and the
  flags. Changing any of them makes every player recompile the game (10-30 min). Runtime, Vulkan and UI changes
  don't, so prefer them. After an id change, a data folder also needs the new id in `extracted/recomp_state.ini`
  (`gamelib_id`), or the start screen says the game code isn't built.
- LF line endings everywhere (`core.autocrlf=false`, set by the setup script).

## Testing and debugging

- Test windows ignore keyboard and controller. Warn the user before starting one, and never kill or replace their
  running game.
- `tools/dev/perf-win.sh`: a scripted run on a scratch copy (never touches the player's save, settings or caches).
  Takes `GAME=`, `EXE=`, `IN=@<recorded input>`, `SAVE=`, `INI=`, `T=`. Settings and data paths must be absolute
  Windows paths, or the run silently uses defaults.
- Record input: `LARECOMP_RECORD_INPUT=<file>`. Replay: `LARECOMP_INPUT=@<file>`.
- `GAME=<install> tools/dev/watch-log.sh`: follows `logs/play.log` live (hitches, errors, crashes, `[shot]`).
- Unit tests: `tools/test_*.py`, listed in `.github/workflows/ci.yml`. On Windows run them with a native Python (not
  MSYS2's, which ignores `TMP`) and the MSYS2 clang on PATH.
- Profiling:
  - `LARECOMP_VK_PROF=1`: ms per second by category in the fps line (recorder, set reuse, key memo stats too).
  - `[slow]` lines: every frame over `LARECOMP_SLOW_FRAME_MS` (default 50) with what it did.
  - `LARECOMP_SAMPLE=<delay>,<dur>` with `LARECOMP_SAMPLE_EXEC=1`: stack sampling of the command-list thread into
    `build/stacks.txt`; symbolize it with `tools/dev/stacks.py`. Without `_EXEC`: every thread's instruction pointer
    (~30 Hz each) into `<data root>/build/samples.txt`, for `tools/dev/samples.py`. Run with `LARECOMP_RENDER_THREAD=0`
    to stack-sample the game thread.
  - `LARECOMP_PROF_SVC=1`: kernel calls over 10 ms, and per-thread call counts (`[svcprof]`).
  - `LARECOMP_LOG_READS=<file>`: every RomFS read with its time and duration.
  - `LARECOMP_RDOC_FRAME=<frame>`: a RenderDoc capture of that frame, with the game's shaders named.
- Windows: never `VirtualQuery` inside the guest window on a hot path. It measures the run of like pages, GBs here,
  ~15 ms a call.
- In game: F1 opens the menu, F9 dumps the next frame's passes, F12 saves a screenshot to `screenshots/`.
- Kill switches for recent changes, to bisect visual bugs:
  - `LARECOMP_VK_GMEM_FAST=0` (with issue #27's uniform-buffer staging, unless `LARECOMP_VK_UBO_STAGE=1`),
    `LARECOMP_VK_UBO_STAGE=0` (that staging alone), `LARECOMP_VK_GFAST_MERGE=0`, `LARECOMP_IB_GUARD=0`,
    `LARECOMP_VK_CLAMP_COLOR=0`, `LARECOMP_WARP_EMU=0`
  - `LARECOMP_VK_SUBMIT_EACH=1`, `LARECOMP_VK_BATCH_DRAWS=<n>`
  - `LARECOMP_RENDER_THREAD=0` (translate on the game thread), `LARECOMP_VK_RECORDER=0`, `LARECOMP_VK_NO_SET_REUSE=1`,
    `LARECOMP_VK_NO_KEY_MEMO=1`, `LARECOMP_VK_NO_CBUF_LEAN=1`
  - `LARECOMP_VK_PAGES_OUTSIDE=0`, `LARECOMP_VK_NO_SLOT_MEMO=1`
  - Odyssey workarounds: `LARECOMP_SMO_PREPASS=1` (draw the depth pre-pass again), `LARECOMP_VK_EQUAL_TOL=0`
    (exact EQUAL depth tests)

## Rules

- Never commit or attach Nintendo files: game files, `extracted/`, `gen/` / `generated/`, keys, fonts, textures,
  saves.
- Mods from GameBanana etc. are not ours to bundle. They go in the player's `mods/` folder only.
- Comments follow the existing style: dense, explaining *why*, with parenthetical asides and the env var that
  changes the behaviour. Match it.
- Guest threads are real host threads. Any shared kernel state needs a lock (`g_klock`, or `g_mlock` for the memory
  map).
