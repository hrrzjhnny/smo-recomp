# Contributing to SMO-Recomp

Bug reports, testing on different hardware and code contributions are all welcome.

## The one hard rule: no Nintendo files

Nothing owned by Nintendo may ever be committed or attached to an issue or pull request:

- no copies of the game in any form, and no keys
- no extracted game files (`extracted/`), no generated code (`gen/`, `generated/`), no fonts (`.bfttf` / Switch `.ttf`)
- no game assets of any kind: textures, models, music, text or level files, not even "just one file for testing"
- no save files

Pull requests that include Nintendo files can't be merged. Screenshots and short clips of the game in bug reports are
fine.

## Reporting bugs

Report bugs as a [GitHub issue](https://github.com/hrrzjhnny/smo-recomp/issues). Please include:

- your platform (Windows / Linux), hardware (CPU, GPU) and window size / aspect ratio
- what you did, what happened, and what you expected (which kingdom, and what was on screen)
- a screenshot or short clip if it's visual
- the log: `lasrecomp.log` next to the program (Linux: in `~/.local/share/smo-recomp`), always the latest run. If the
  problem was in an earlier run, attach that run's `lasrecomp-backup-*.log` (by date modified).

## Which branch to work from

Development happens on `smo`. Base your work on it, open your pull request against it, and rebase if it has moved.

## Building

See [README.md](README.md), [docs/BUILD-windows.md](docs/BUILD-windows.md) and [docs/linux.md](docs/linux.md). In
short: extract your own game files (Super Mario Odyssey 1.3.0), `make gen` once to recompile the game code from them,
then `make -j`.

## Project layout

- `tools/gen.py`, `lifter.py`, `analyze.py`, `simd_c.py`, `flagfuse.py`, `regpromote.py`: the recompiler. It
  translates the game's executables into C. `tools/smo_patches.py` holds Odyssey's code patches applied during
  generation; each patch site checks the original instruction word, so a wrong address fails loudly.
  Changing any generator source changes the game library's id (`GAMELIB_ID` in the Makefile), so every player
  recompiles. Prefer runtime changes where you can.
- `runtime/`: the host side.
  - `kernel.c`, `loader.c`, `services/`: the Switch OS replacement.
  - `hle/`: host-side replacements for game and SDK functions (`smo.c`: Odyssey-specific ones).
  - `nvn/`: the graphics layer. The Vulkan backend (`vulkan/`), the shader translator (`maxwell/translate.c`) and
    the render thread (`rqueue.c`).
  - `ui/`: the start screen (`launcher.mm`), the F1 menu (`menu.mm`) and the updater.
- `tools/dev/`: build, release, scripted-run and profiling scripts.
- `tools/test_*.py`: unit tests (below).

Some code inherited from LAS Recomp (*Link's Awakening*) is still in the tree: the address tables in
`runtime/game_addresses/` and `tools/patches.py`. Odyssey doesn't use them.

## Testing your change

- Build cleanly (`make -j`).
- Test in game, and look at the result: a fix isn't verified until you've seen it work. Scripted runs replay recorded
  input (`LARECOMP_RECORD_INPUT=<file>`, then `LARECOMP_INPUT=@<file>`). Give them a scratch save folder
  (`LARECOMP_SAVE_DIR`) so your own saves stay untouched. Many debug switches are documented where they are defined:
  grep for `getenv("LARECOMP_`.
- State that must be cleared when the game reboots in place ("Title screen") goes in an `RT_ON_RESET` hook (see
  `runtime/hle.h`).
- For an automated Vulkan validation run, set `LARECOMP_VK_VALIDATION_STOP=1`. It needs the Khronos validation layer
  and exits with a failure status on the first validation error.

## Tests

The unit tests need no game files. `.github/workflows/ci.yml` lists the ones CI runs. Run them with a native Python
3.12 and `clang` / `clang++` on PATH (`CC` / `CXX` override them), for example:

    python tools/test_save.py            # save handlers against temporary files
    python tools/test_game_identity.py   # only Super Mario Odyssey 1.3.0 is set up and compiled
    python tools/test_settings.py        # settings parser and defaults
    python tools/test_build_cache.py     # game-code build cache and scheduler

On Windows, also run `python tools/test_windows_processes.py`. On Linux,
`DEPS=<prefix with SDL3> python tools/test_data_dir.py` checks the data folder.

## Code style

- Match the surrounding code: its naming, structure and comment density. Comments explain *why* (what the game does,
  what an address is, which bug showed the problem), not what the next line does.
- Settings get short labels, not paragraphs.

## Pull requests

- Keep each pull request focused on one change.
- Describe what changed, why, and how you tested it (platform, screenshots).
- Don't include personal paths or information in code, comments or commit messages.

## License

By contributing, you agree that your contributions are licensed under the project's [MIT License](LICENSE).
