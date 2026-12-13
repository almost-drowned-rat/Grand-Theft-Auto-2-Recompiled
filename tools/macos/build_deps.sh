#!/usr/bin/env bash
# build_deps.sh - the macOS release's own builds of its dependencies (Apple Silicon, macOS 13 or newer), as
# tools/linux/build_deps.sh for Linux: Homebrew's builds need the macOS they were built on, these run from macOS 13.
#   unshield 1.6.2 (MIT; the player's first start unpacks the GTA 2 freeware installer's data1.cab with it - the
#   system's zlib), SDL3 3.4.18 (zlib licence; shared: libSDL3.0.dylib, the game's, and the Vulkan headers).
#
#   bash tools/macos/build_deps.sh --unshield <unshield 1.6.2 source> --sdl3 <SDL 3.4.18 source> --out <prefix>
#
# All paths absolute. Out: <prefix>/{bin/unshield,lib/libSDL3.0.dylib,lib/cmake/SDL3,include/vulkan}.
set -euo pipefail
UNSHIELD= SDL3= OUT=
while [ $# -gt 0 ]; do
    case "$1" in
        --unshield) UNSHIELD="$2"; shift 2 ;;
        --sdl3) SDL3="$2"; shift 2 ;;
        --out) OUT="$2"; shift 2 ;;
        *) echo "unknown argument $1" >&2; exit 2 ;;
    esac
done
for v in UNSHIELD SDL3 OUT; do
    [ -n "${!v}" ] || { echo "missing --$(echo "$v" | tr '[:upper:]' '[:lower:]') (see the header)" >&2; exit 2; }
done
export MACOSX_DEPLOYMENT_TARGET="${MACOSX_DEPLOYMENT_TARGET:-13.0}"
TC=(-G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES=arm64
    -DCMAKE_OSX_DEPLOYMENT_TARGET="$MACOSX_DEPLOYMENT_TARGET" -DCMAKE_INSTALL_PREFIX="$OUT" -DCMAKE_INSTALL_LIBDIR=lib
    -DCMAKE_FIND_FRAMEWORK=LAST -DCMAKE_IGNORE_PREFIX_PATH=/opt/homebrew)
B="$OUT/build"
mkdir -p "$B" "$OUT/bin" "$OUT/include"

echo "== unshield (the system's zlib)"
cmake -S "$UNSHIELD" -B "$B/unshield" "${TC[@]}" -DBUILD_STATIC=ON -DUSE_OUR_OWN_MD5=ON -DBUILD_TESTING=OFF \
    -DCMAKE_DISABLE_FIND_PACKAGE_OpenSSL=ON > "$B/unshield.log"
ninja -C "$B/unshield" >> "$B/unshield.log"
cp "$B/unshield/src/unshield" "$OUT/bin/unshield"
strip -x "$OUT/bin/unshield"
cp "$UNSHIELD/LICENSE" "$OUT/unshield-LICENSE.txt"

# the Vulkan headers the runtime compiles against (SDL3's own copy, as on Linux; MoltenVK is loaded at run time)
cp -r "$SDL3/src/video/khronos/vulkan" "$SDL3/src/video/khronos/vk_video" "$OUT/include/"

echo "== SDL3 (shared)"
cmake -S "$SDL3" -B "$B/sdl3" "${TC[@]}" -DSDL_SHARED=ON -DSDL_STATIC=OFF -DSDL_TEST_LIBRARY=OFF -DSDL_TESTS=OFF \
    -DSDL_EXAMPLES=OFF > "$B/sdl3.log"
ninja -C "$B/sdl3" install >> "$B/sdl3.log"
cp "$SDL3/LICENSE.txt" "$OUT/SDL3-LICENSE.txt"

# nothing from Homebrew, and nothing newer than the deployment target
for f in "$OUT/bin/unshield" "$OUT/lib/libSDL3.0.dylib"; do
    if otool -L "$f" | tail -n +2 | grep -q /opt/homebrew; then echo "$f links Homebrew" >&2; exit 1; fi
    min="$(vtool -show-build "$f" | awk '/minos/{print $2; exit}')"
    [ "$min" = "$MACOSX_DEPLOYMENT_TARGET" ] || { echo "$f: minos $min, not $MACOSX_DEPLOYMENT_TARGET" >&2; exit 1; }
done
echo "deps in $OUT (macOS $MACOSX_DEPLOYMENT_TARGET or newer)"
