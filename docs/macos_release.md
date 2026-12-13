# macOS release (zip)

`tools/macos/release_macos.sh` builds `GTA2-macos-arm64.zip`: a folder with `gta2_launcher`, for Apple Silicon and
macOS 13 or newer. It holds no game code and no game data. The player's first start builds the game from his own
GTA 2 freeware installer (`GTA2.exe`, the 2004 Rockstar release, ~362 MB), as on Linux.

## What is in it

- `gta2_launcher`: the launcher (GPL-3.0-or-later, the same as Linux's: the SDL window in the Windows 2000 look).
- `recomplauncher.json`, `icon.png`, and a `README.txt` with the two steps below.
- The payload, a zip appended to the launcher (the same trailer as Linux's):
  - the port and runtime as static libraries (`GTA2_PORT_ONLY=ON`)
  - `libSDL3.0.dylib` and `libMoltenVK.dylib` (Vulkan on Metal), both copied beside the game in `data/`
  - `unshield`
  - `setup_build.py`, `config/` and `src/gta2_manual.c`
  - the winrecomp lifter (`tools/`, `templates/`)
  - Python 3.12 (python-build-standalone) with capstone and pefile
  - `lift.txt`, `build.txt`, `toolchain.txt`, `release.txt` and `LICENSES/`

There is no compiler bundle. Apple's SDK may not be shipped, so the game is compiled with the system's compiler,
`/usr/bin/clang` from the Xcode Command Line Tools (`toolchain.txt`: `clang /usr/bin/clang`). When they are missing,
the launcher runs `xcode-select --install`, macOS shows its installer window, and the player starts the launcher
again afterwards.

The game finds MoltenVK beside itself: on macOS the runtime sets `SDL_VULKAN_LIBRARY` to `libMoltenVK.dylib` next to
the executable when it is there and the player did not set it. There is no Vulkan loader in the release.

## Building it

Nothing from Homebrew goes into the release: its builds need the macOS version they were built on. Homebrew is only
used for the build tools (`cmake`, `ninja`) and MoltenVK (its build runs from macOS 12).

1. `tools/macos/build_deps.sh` builds unshield 1.6.2 and SDL3 3.4.18 for macOS 13. It also copies SDL3's Vulkan headers.

       bash tools/macos/build_deps.sh --unshield <unshield 1.6.2 source> --sdl3 <SDL 3.4.18 source> --out <deps>

2. The release:

       bash tools/macos/release_macos.sh --release v1.3.5-macos.1 --out <abs folder> --deps <deps> \
           --sdl3 <SDL 3.4.18 source> --python <python-build-standalone 3.12, aarch64-apple-darwin> \
           --moltenvk <libMoltenVK.dylib> --moltenvk-licence <MoltenVK's LICENSE>

   - The Python can be uv's own copy (`uv python install 3.12`, under `~/.local/share/uv/python/`).
   - capstone and pefile come from `../winrecomp/.venv` by default (`--site-packages` to change it).
   - The script stops when a program or library needs a macOS newer than 13 or links anything from Homebrew.
   - Out: `<out>/release/` holds the zip and `SHA256SUMS.txt`.

## The player's first start

1. The release is not signed with an Apple Developer ID, so macOS quarantines it after the download. Once, in
   Terminal, in the unpacked folder:

       xattr -dr com.apple.quarantine .

2. Start `./gta2_launcher` and pick `GTA2.exe`. The launcher unpacks the game into `game/`, lifts `gta2.exe` and
   `binkw32.dll`, then compiles and links into `data/gta2_recomp` (a few minutes, once). Later starts go straight
   into the game.
