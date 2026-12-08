#!/usr/bin/env bash
# release_macos.sh - GTA 2 Recompiled's macOS release (Apple Silicon, macOS 13 or newer): GTA2-macos-arm64.zip, a
# folder with gta2_launcher, as tools/linux/release_linux.sh's tar.gz. It holds no game code and no game data: the
# launcher (launcher/, GPL-3.0) carries a payload - the port and the runtime prebuilt as static libraries
# (GTA2_PORT_ONLY), SDL3 as libSDL3.0.dylib, MoltenVK (Vulkan on Metal) as libMoltenVK.dylib, unshield, the winrecomp
# lifter with an embedded Python (+ capstone, pefile), tools/setup_build.py, config/ - and the player's first start
# builds the game from his own GTA 2 freeware installer (GTA2.exe) into data/ beside the launcher.
# The compiler is the system's (/usr/bin/clang, the Xcode Command Line Tools - Apple's SDK may not be shipped); the
# launcher asks macOS to install them when they are missing. Nothing is downloaded.
#
#   bash tools/macos/release_macos.sh --release v1.3.5-macos.1 --out <folder>
#        --deps <tools/macos/build_deps.sh's prefix> --sdl3 <the SDL 3.4.18 source (the launcher links it in)>
#        --python <a python-build-standalone 3.12 install for aarch64-apple-darwin (e.g. uv's)>
#        --moltenvk <libMoltenVK.dylib, macOS 13 or older as its minimum> --moltenvk-licence <its LICENSE, Apache-2.0>
#        [--site-packages <a Python site-packages with capstone 5.0.x and pefile; default ../winrecomp/.venv's>]
#
# All paths absolute. Out: <out>/release/{GTA2-macos-arm64.zip, SHA256SUMS.txt}.
set -euo pipefail
RELEASE= OUT= DEPS= SDL3_SRC= PY= MVK= MVK_LIC= SITE=
while [ $# -gt 0 ]; do
    case "$1" in
        --release) RELEASE="$2"; shift 2 ;;
        --out) OUT="$2"; shift 2 ;;
        --deps) DEPS="$2"; shift 2 ;;
        --sdl3) SDL3_SRC="$2"; shift 2 ;;
        --python) PY="$2"; shift 2 ;;
        --moltenvk) MVK="$2"; shift 2 ;;
        --moltenvk-licence) MVK_LIC="$2"; shift 2 ;;
        --site-packages) SITE="$2"; shift 2 ;;
        *) echo "unknown argument $1" >&2; exit 2 ;;
    esac
done
for v in RELEASE OUT DEPS SDL3_SRC PY MVK MVK_LIC; do
    [ -n "${!v}" ] || { echo "missing an argument for $v (see the header)" >&2; exit 2; }
done
[ ${#RELEASE} -le 32 ] || { echo "--release: at most 32 bytes" >&2; exit 2; }
HERE="$(cd "$(dirname "$0")" && pwd)"
PORT="$(cd "$HERE/../.." && pwd)"
TOOLKIT="$(cd "$PORT/../winrecomp" && pwd)"
if [ -n "${NETVER_OK:-}" ]; then sh "$PORT/tools/check_netver.sh" --ok "$NETVER_OK"; else sh "$PORT/tools/check_netver.sh"; fi \
    || { echo "release stopped: network version (tools/check_netver.sh)" >&2; exit 2; }
export MACOSX_DEPLOYMENT_TARGET=13.0
mkdir -p "$OUT"
OUT="$(cd "$OUT" && pwd)"
[ -n "$SITE" ] || SITE="$(ls -d "$TOOLKIT"/.venv/lib/python3*/site-packages | head -1)"
[ -d "$SITE/capstone" ] && [ -f "$SITE/pefile.py" ] || { echo "no capstone / pefile in $SITE" >&2; exit 2; }
ZIP_BASE=GTA2
ZIP_NAME=GTA2-macos-arm64.zip
LAUNCHER=gta2_launcher
# nothing from Homebrew in the release: its builds need the macOS they were built on
TC=(-G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_OSX_DEPLOYMENT_TARGET="$MACOSX_DEPLOYMENT_TARGET"
    -DCMAKE_FIND_FRAMEWORK=LAST -DCMAKE_IGNORE_PREFIX_PATH=/opt/homebrew)
minos() { vtool -show-build "$1" | awk '/minos/{print $2; exit}'; }
older_or_equal() { [ "$(printf '%s\n%s\n' "$1" "$2" | sort -V | head -1)" = "$1" ]; }

echo "== the port and the runtime (static libraries, GTA2_PORT_ONLY)"
rm -rf "$OUT/build-port"
cmake -S "$PORT" -B "$OUT/build-port" "${TC[@]}" -DSDL3_DIR="$DEPS/lib/cmake/SDL3" \
    -DWR_VULKAN_INCLUDE_DIR="$DEPS/include" -DGTA2_PORT_ONLY=ON > "$OUT/build-port.configure.log"
ninja -C "$OUT/build-port" > "$OUT/build-port.log"

echo "== the launcher"
rm -rf "$OUT/build-launcher"
cmake -S "$PORT/launcher" -B "$OUT/build-launcher" "${TC[@]}" -DGTA2_LAUNCHER_SDL3="$SDL3_SRC" \
    -DGTA2_LAUNCHER_ICON="$PORT/assets/icon_64.bmp" > "$OUT/build-launcher.configure.log"
ninja -C "$OUT/build-launcher" > "$OUT/build-launcher.log"

echo "== the payload"
S="$OUT/payload"
rm -rf "$S"
mkdir -p "$S/lib" "$S/bin" "$S/LICENSES" "$S/winrecomp"
cp "$OUT/build-port/libgta2_port.a" "$OUT/build-port/winrecomp_rt/libwinrecomp_rt.a" \
   "$OUT/build-port/winrecomp_rt/shaderpack/libxbox_shaderpack.a" "$S/lib/"
cp -L "$DEPS/lib/libSDL3.0.dylib" "$S/lib/libSDL3.0.dylib"
# MoltenVK beside the game (the runtime points SDL at it); its own name @rpath-relative, signed again ad hoc
cp -L "$MVK" "$S/lib/libMoltenVK.dylib"
chmod u+w "$S/lib/libMoltenVK.dylib"
install_name_tool -id @rpath/libMoltenVK.dylib "$S/lib/libMoltenVK.dylib" 2>/dev/null
codesign -f -s - "$S/lib/libMoltenVK.dylib" 2>/dev/null
cp "$DEPS/bin/unshield" "$S/bin/unshield"
cp "$PORT/tools/setup_build.py" "$S/setup_build.py"
cp -r "$PORT/config" "$S/config"
# config/game.toml's exclude_manual = "../src/gta2_manual.c" (as on Linux)
mkdir -p "$S/src"
cp "$PORT/src/gta2_manual.c" "$S/src/gta2_manual.c"
# the lifter: the toolkit's tools/ (without its tests) and templates/
(cd "$TOOLKIT" && find tools templates -type f ! -path '*/__pycache__/*' ! -name '*.pyc' ! -name 'test_*.py' \
     -exec sh -c 'mkdir -p "$0/$(dirname "$1")" && cp "$1" "$0/$1"' "$S/winrecomp" {} \;)
cp "$TOOLKIT/LICENSE" "$S/LICENSES/winrecomp-LICENSE.txt"
[ -f "$TOOLKIT/NOTICE" ] && cp "$TOOLKIT/NOTICE" "$S/LICENSES/winrecomp-NOTICE.txt"
# Python (python-build-standalone 3.12) with capstone and pefile; its tests, IDLE, Tk and pip left out
cp -RL "$PY" "$S/python"
PYV="$(basename "$(ls -d "$S"/python/lib/python3.1[0-9] | head -1)")"
SP="$S/python/lib/$PYV"
rm -rf "$SP/test" "$SP/idlelib" "$SP/tkinter" "$SP/turtledemo" "$SP/ensurepip" "$SP/lib2to3" \
       "$SP/site-packages"/pip* "$SP/EXTERNALLY-MANAGED" "$S/python/share" "$S/python/include"
rm -f "$S/python/bin"/{pip,pip3,"pip$(echo "$PYV" | sed 's/python//')",idle3,"idle$(echo "$PYV" | sed 's/python//')",2to3*}
cp -a "$SITE/capstone" "$SITE/pefile.py" "$SITE/peutils.py" "$SITE/ordlookup" "$SP/site-packages/"
find "$S/python" -name __pycache__ -prune -exec rm -rf {} +
cp "$SP/LICENSE.txt" "$S/LICENSES/python-LICENSE.txt"
cp "$SITE"/capstone-*.dist-info/LICENSE* "$S/LICENSES/capstone-LICENSE.txt" 2>/dev/null \
    || cp "$SITE"/capstone-*.dist-info/licenses/LICENSE* "$S/LICENSES/capstone-LICENSE.txt"
cp "$SITE"/pefile-*.dist-info/LICENSE* "$S/LICENSES/pefile-LICENSE.txt" 2>/dev/null \
    || cp "$SITE"/pefile-*.dist-info/licenses/LICENSE* "$S/LICENSES/pefile-LICENSE.txt"
"$S/python/bin/$PYV" -I -c "import capstone, pefile" || { echo "the bundled Python cannot import capstone/pefile" >&2; exit 1; }
cp "$PORT/launcher/LICENSE" "$S/LICENSES/launcher-GPL-3.0.txt"
cp "$PORT/launcher/third_party/miniz/LICENSE" "$S/LICENSES/miniz-MIT.txt"
cp "$PORT/launcher/fonts/LiberationFonts-OFL.txt" "$S/LICENSES/LiberationFonts-OFL.txt"
cp "$DEPS"/SDL3-LICENSE.txt "$DEPS"/unshield-LICENSE.txt "$S/LICENSES/"
cp "$MVK_LIC" "$S/LICENSES/MoltenVK-Apache-2.0.txt"
# the system's compiler; no compiler bundle
printf 'format\t2\nclang\t/usr/bin/clang\npython\tpython/bin/%s\n' "$PYV" > "$S/toolchain.txt"
# the steps (launcher.c), as on Linux
T=$'\t'
cat > "$S/lift.txt" <<EOF
# the first-start build (tools/setup_build.py): check / extract run by themselves, then the rest in order
check${T}{TOOLS}/setup_build.py${T}check${T}--game${T}{GAME}
extract${T}{TOOLS}/setup_build.py${T}extract${T}--installer${T}{INPUT}${T}--unshield${T}{TOOLS}/bin/unshield${T}--work${T}{WORK}${T}--game${T}{GAME}
extract-folder${T}{TOOLS}/setup_build.py${T}extract${T}--folder${T}{INPUT}${T}--work${T}{WORK}${T}--game${T}{GAME}
lift-gta2${T}{TOOLS}/setup_build.py${T}lift${T}--game${T}{GAME}${T}--toolkit${T}{TOOLS}/winrecomp${T}--config${T}{TOOLS}/config${T}--work${T}{WORK}${T}--module${T}gta2
lift-bink${T}{TOOLS}/setup_build.py${T}lift${T}--game${T}{GAME}${T}--toolkit${T}{TOOLS}/winrecomp${T}--config${T}{TOOLS}/config${T}--work${T}{WORK}${T}--module${T}bink
EOF
# the compile (CMakeLists.txt's gta2_gen / bink_gen) and the link (the port whole, the runtime, SDL3), for macOS 13
# on Apple Silicon; libSDL3.0.dylib and libMoltenVK.dylib beside the game (rpath @executable_path)
CC=(cc -arch arm64 "-mmacosx-version-min=$MACOSX_DEPLOYMENT_TARGET" -x c -std=gnu11 -O2 -DNDEBUG -w -fwrapv
    -fno-strict-aliasing)
LINK=(link -arch arm64 "-mmacosx-version-min=$MACOSX_DEPLOYMENT_TARGET" "{OBJECTS}"
      -Xlinker -force_load -Xlinker "{TOOLS}/lib/libgta2_port.a"
      "{TOOLS}/lib/libwinrecomp_rt.a" "{TOOLS}/lib/libxbox_shaderpack.a" "{TOOLS}/lib/libSDL3.0.dylib" -lm
      -Xlinker -rpath -Xlinker @executable_path -o "{OUT}")
{
    echo "# the game's compile and link (tools/macos/release_macos.sh)"
    (IFS=$'\t'; echo "${CC[*]}")
    printf 'glob\t{WORK}/gen/gta2/src\t.c\nglob\t{WORK}/gen/bink/src\t.c\n'
    (IFS=$'\t'; echo "${LINK[*]}")
    printf 'copy\t{TOOLS}/lib/libSDL3.0.dylib\t{DATA}/libSDL3.0.dylib\n'
    printf 'copy\t{TOOLS}/lib/libMoltenVK.dylib\t{DATA}/libMoltenVK.dylib\n'
} > "$S/build.txt"
printf '%s' "$RELEASE" > "$S/release.txt"

# every program and library in the release runs on macOS 13 and links nothing from Homebrew
for f in "$OUT/build-launcher/gta2_launcher" "$S/lib/libSDL3.0.dylib" "$S/lib/libMoltenVK.dylib" "$S/bin/unshield" \
         "$S/python/bin/$PYV"; do
    if otool -L "$f" | tail -n +2 | grep -q /opt/homebrew; then echo "$f links Homebrew" >&2; exit 1; fi
    older_or_equal "$(minos "$f")" "$MACOSX_DEPLOYMENT_TARGET" || { echo "$f needs macOS $(minos "$f")" >&2; exit 1; }
done
echo "  everything runs on macOS $MACOSX_DEPLOYMENT_TARGET or newer"

echo "== the launcher with its payload"
cp "$OUT/build-launcher/gta2_launcher" "$OUT/launcher-plain"
strip -x "$OUT/launcher-plain"
codesign -f -s - "$OUT/launcher-plain" 2>/dev/null
python3 -I - "$S" "$OUT/launcher-plain" "$OUT/launcher-payload" "$RELEASE" <<'PY'
import glob, os, shutil, stat, struct, sys, zipfile
stage, launcher, out, release = sys.argv[1:5]
zp = out + ".zip"
with zipfile.ZipFile(zp, "w", zipfile.ZIP_DEFLATED, compresslevel=6) as z:
    for p in sorted(glob.glob(os.path.join(stage, "**", "*"), recursive=True)):
        if os.path.isfile(p) and not os.path.islink(p):
            z.write(p, os.path.relpath(p, stage))       # (its mode kept: the programs)
with open(out, "wb") as o:
    o.write(open(launcher, "rb").read())
    offset = o.tell()
    with open(zp, "rb") as f:
        shutil.copyfileobj(f, o, 1 << 20)
    # the trailer (launcher.c read_trailer): magic, the payload's offset, the release
    o.write(b"XRPAYLD1" + struct.pack("<Q", offset) + release.encode().ljust(32, b"\0"))
os.chmod(out, 0o755)
os.remove(zp)
print("  launcher + payload: %.1f MB" % (os.path.getsize(out) / 2 ** 20))
PY

echo "== the zip"
rm -rf "$OUT/release" "$OUT/zip-stage"
mkdir -p "$OUT/release" "$OUT/zip-stage/$ZIP_BASE"
cp "$OUT/launcher-payload" "$OUT/zip-stage/$ZIP_BASE/$LAUNCHER"
cp "$PORT/assets/icon_256.png" "$OUT/zip-stage/$ZIP_BASE/icon.png"
cp "$PORT/recomplauncher.json" "$OUT/zip-stage/$ZIP_BASE/recomplauncher.json"
cat > "$OUT/zip-stage/$ZIP_BASE/README.txt" <<EOF
Grand Theft Auto 2 Recompiled $RELEASE for macOS (Apple Silicon, macOS 13 or newer).

1. Once, in Terminal, in this folder (the release is not signed by an Apple developer, so macOS blocks it otherwise):
     xattr -dr com.apple.quarantine .
2. Start ./$LAUNCHER and pick your GTA 2 freeware installer (GTA2.exe, the 2004 Rockstar release).
   The first start builds the game in this folder (a few minutes, once) with Apple's compiler: if the Xcode
   Command Line Tools are missing, macOS offers to install them - start the launcher again afterwards.
EOF
(cd "$OUT/zip-stage" && ditto -c -k --keepParent --norsrc "$ZIP_BASE" "$OUT/release/$ZIP_NAME")
rm -rf "$OUT/zip-stage" "$OUT/launcher-plain"
(cd "$OUT/release" && shasum -a 256 "$ZIP_NAME" > SHA256SUMS.txt && cat SHA256SUMS.txt)
echo "done: $OUT/release/$ZIP_NAME"
