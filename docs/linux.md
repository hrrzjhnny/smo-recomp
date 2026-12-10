# SMO-Recomp on Linux (x86-64, aarch64)

Status: **untested with Super Mario Odyssey.** The Linux build, packaging and runtime come from PokeV-Recomp, where
they ran on x86-64. Odyssey has only been played on Windows so far. aarch64 is experimental: cross-compiled, never run
on real hardware. `make appimage` / `make appimages` package the AppImages.

## Running the AppImage
    chmod +x SMO-Recomp-linux-x86_64.AppImage
    ./SMO-Recomp-linux-x86_64.AppImage

Needs:
- a distribution with glibc 2.35 or newer (Ubuntu 22.04, Debian 12, Fedora 36, Arch, ...)
- a Vulkan 1.3 driver (Mesa RADV / ANV / NVK / Turnip / Asahi Honeykrisp, or NVIDIA's)
- on x86-64, a CPU with AVX2 (2013 or newer)

On Linux 6.7 or newer the renderer also gets page write tracking (userfaultfd + PAGEMAP_SCAN, like Windows' write
watch). Older kernels run without it (the log says `[plat] no page write tracking: ...`); `LARECOMP_WRITE_TRACKING=0`
turns it off.

Set the game up on the start screen with your own Super Mario Odyssey dump (base `.nsp` / `.xci`, the 1.3.0 update
`.nsp` and your `prod.keys`, also found in `~/.switch`) or an extracted 1.3.0 folder. Other versions and other games'
files are refused with the reason on screen.

Game files, saves, settings (`larecomp.ini`) and shader caches live in `$XDG_DATA_HOME/smo-recomp`
(`~/.local/share/smo-recomp` by default). The log is `lasrecomp.log` there, plus up to five
`lasrecomp-backup-*.log`; started from a terminal it prints there instead. `LARECOMP_DATA_ROOT=<dir>` uses another
folder.

Controllers work through SDL3's gamepad support (bundled): Xbox, PlayStation, Switch Pro / Joy-Con and other pads,
plugged in or paired while the game runs. SDL's own drivers (rumble, LEDs, gyro on PlayStation / Switch pads) need
access to `/dev/hidraw*`, which most distributions give through Steam's udev rules (`steam-devices`, or Steam
installed); without them the controller still works through the kernel driver.

If the AppImage won't start with a FUSE error, install your distribution's `fuse3` package, or run it with
`APPIMAGE_EXTRACT_AND_RUN=1`.

## Building from source
Ubuntu / Debian packages (other distributions: the same libraries under their names). SDL3 must be 3.4 or newer;
where the distribution ships an older one, `tools/linux/build_deps.sh` builds the pinned version the AppImage uses
(into `build/linux/<arch>/deps`).

    sudo apt install clang lld make pkg-config python3-venv libsdl3-dev libavformat-dev libavcodec-dev \
        libavutil-dev libswscale-dev libvulkan-dev libshaderc-dev libvulkan-memory-allocator-dev glslc vulkan-tools

shaderc is linked the way its pkg-config file says (`libshaderc_shared` on Arch, Fedora, ...); to choose yourself:
`make SHADERC=-lshaderc_shared` (or `-lshaderc`).

Then from the repo root:

    python3 -m venv tools/venv && tools/venv/bin/pip install lz4 capstone unicorn
    make -j         # the start screen only (no game code yet): set up the game files there, or put extracted/ here
    make gen        # once: recompile the game from your own game files
    make -j         # -> build/smo and the game code library build/lasgame.so

Run `./build/smo` from the repo root. With `extracted/` in the starting folder it uses that folder for everything
(dev mode) instead of `~/.local/share/smo-recomp`.

`ARCH` picks the target separately from the OS. The generated code differs per arch: aarch64 runs the guest's FP/SIMD
as inline asm, x86-64 lowers it to C with `-march=x86-64-v3` (as on Windows), and `make gen` passes the matching
`--simd`. A cross build (`ARCH=aarch64` on an x86-64 machine, `SYSROOT=<arm64 root filesystem>`) keeps its own
`generated-aarch64/` and `build/aarch64/`.

## Packaging (AppImage)
Needs podman (and, for aarch64 on an x86-64 machine, `qemu-user-static` / `qemu-user-binfmt`).

    make appimage                # this machine's arch -> build/dist/SMO-Recomp-<version>-linux-<arch>.AppImage
    make appimage ARCH=aarch64   # on x86-64: cross-compiled
    make appimages               # both

Everything is built in Ubuntu 22.04 containers (`tools/linux/Containerfile`), so the result runs on glibc 2.35+:
SDL3, an LGPL-only FFmpeg (only the movie codecs) and shaderc from pinned sources (`tools/linux/build_deps.sh`), then
the program against them (`tools/linux/package.sh`). The game code generator helper (`tools/linux/gen_helper.sh`)
is frozen by PyInstaller in a container of the target arch, since PyInstaller only builds for the machine it runs on.
The generated game code comes from the host (`generated/`, `generated-aarch64/`; `make appimage` runs `make gen` for it
when missing).

The AppImage holds `SMO-Recomp`, `lasgen/`, `zig/` and `gamelib-src/` (what the start screen builds the game code
with on the player's machine), the start screen font and the bundled libraries (SDL3, FFmpeg, shaderc). glibc,
libstdc++, the Vulkan loader and the GPU drivers are the system's. No game code, game files or Nintendo fonts.
