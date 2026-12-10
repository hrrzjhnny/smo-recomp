<div align="center">

<img src="docs/icon/icon_1024.png" alt="SMO-Recomp icon" width="140">

# SMO-Recomp

**A static recompilation of *Super Mario Odyssey* (1.3.0) to native PC code, running on Vulkan.**

</div>

---

> [!WARNING]
> **Work in progress.** The game boots, plays and runs at 60 fps on the machines it has been tried on, but expect
> graphical glitches, crashes and missing features. There are no releases yet: build it from source (below).

SMO-Recomp turns the game's ARM64 code into C ahead of time and compiles it for your PC. The runtime re-implements the
Switch's operating system services and translates its GPU (NVN) to Vulkan. You need your own copy of the game: nothing
of Nintendo's is in this repository.

## Status

- **Supported:** Super Mario Odyssey **1.3.0** (the base game with update v393216). The 1.0.0 base game alone is
  refused with a message asking for the update; other games' files are refused.
- **Works:** booting, the title screen, gameplay, saving, movies, audio, keyboard / mouse and controllers, 60 fps.
- **Known problems:**
  - A kingdom's first frames can skip scene draws while its shaders are built.
  - The depth pre-pass is skipped as a workaround for black wedges over the scenery.
  - A render scale other than 1x draws the scene into a corner, so the resolution is held at 1x and the menu hides it.
  - Rarely, the grass glows bright green.

## Requirements

| Component | Minimum |
|---|---|
| Operating system | Windows 10/11 64-bit (Linux x86-64 builds exist but are untested) |
| Processor | x86-64 with AVX2 |
| Graphics card | Vulkan 1.3 |
| Storage | ~15 GB free |

## Setting up

1. Build SMO-Recomp (see [Building](#building)).
2. Have your own copy of the game ready, in one of these forms:
   - the game extracted (`exefs` and `romfs` folders) at version 1.3.0, or
   - your dump: the base game (`.xci` or `.nsp`), the 1.3.0 update (`.nsp`) and the `prod.keys` from your own console.
3. Run `SMO-Recomp.exe` (dev builds: `smo.exe`). On the start screen, choose the folder with your game files and click
   **Set up the game**.
4. The first setup recompiles the game's code on your PC. That takes 10 to 30 minutes and happens once, or again when
   an update changes how the code is generated.
5. Click **Play**.

Saves are kept in `save/smo/` and settings in `larecomp.ini`, next to the program. On Linux they are in
`~/.local/share/smo-recomp`.

## Controls

The F1 menu lists every key and button, and lets you rebind them. Fixed keys:

| Key | Action |
|---|---|
| F1 | Settings menu |
| F9 | Dump the next frame's render passes into `build/` (diagnostics) |
| F10 | Performance overlay |
| F11 | Toggle fullscreen |
| F12 | Save a screenshot to `screenshots/` |

## Building

Windows, from an MSYS2 UCRT64 or Git Bash shell. One-time setup: `tools/setup_windows.ps1`. Then:

    (export PATH="/c/msys64/ucrt64/bin:/c/msys64/usr/bin:$PATH"; make -j"$(nproc)" GEN=../gen B=build/smo all)

`GEN` is where the generated game code goes: `make gen` writes it there from your extracted `exefs/`.

- Release builds: `make dist` (Windows) or `make appimage` (Linux). See [docs/BUILD-windows.md](docs/BUILD-windows.md)
  and [docs/linux.md](docs/linux.md).
- Unit tests: the `tools/test_*.py` scripts. CI runs them; see `.github/workflows/ci.yml` for the list.

## Credits

SMO-Recomp is a fork, and most of its code comes from the projects before it:

- **Peiikai**: [LAS Recomp](https://github.com/peiikai/LASRecomp), the static recompiler, the runtime architecture and
  the Maxwell shader translator for *Link's Awakening* that everything here is built on
  ([its README](docs/LASRecomp-README.md)).
- **Hexveil404**: [PokeZ-ARecomp](https://github.com/Hexveil404/PokeZ-ARecomp), which brought more Switch OS services.
- **didslima, fabioschmidt01 and contributors**: [PokeV-Recomp](https://github.com/didslima/PokeV-Recomp), the direct
  parent: the launcher, updater, CI, Linux AppImage, upscalers and many runtime fixes. Its contributors are listed in
  its README.
- **Ryujinx project**: the behavioural reference for the Switch kernel and the NVN GPU.
- **Open-source libraries**: SDL3, FFmpeg, Dear ImGui, Vulkan Memory Allocator, Shaderc, AMD FSR, SMAA, Intel XeSS SDK
  and LibHac. They keep their own licenses in `third_party/`.

SMO-Recomp's own code is under the [MIT license](LICENSE).

## Legal notice

*SMO-Recomp* is a fan-made research and preservation project. It is **not** endorsed by, affiliated with or sponsored
by Nintendo. *Super Mario Odyssey* is a trademark of Nintendo. No Nintendo code, game binary, texture, model or font
is distributed in this repository. To play, you need your own legally obtained copy of the game.
