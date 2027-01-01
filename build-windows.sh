#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BOX="${REALRTCW_DISTROBOX:-fedora}"
BUILD_DIR="${SOFIA_WINDOWS_BUILD_DIR:-$ROOT/build/windows-portable-x64}"
OUTPUT_DIR="${SOFIA_WINDOWS_OUTPUT_DIR:-$ROOT/dist}"
BLOOD_PK3="${SOFIA_BLOOD_PK3:-$HOME/.realrtcw/main/zzzz_sofia_blood.pk3}"
FFMPEG_DIR="${FFMPEG_WINDOWS_DIR:-$ROOT/.deps/ffmpeg-windows}"

if [[ "${1:-}" != "--inside-distrobox" ]]; then
    command -v distrobox >/dev/null || { echo "Install Distrobox first." >&2; exit 1; }
    exec distrobox enter "$BOX" -- env \
        SOFIA_WINDOWS_BUILD_DIR="$BUILD_DIR" SOFIA_WINDOWS_OUTPUT_DIR="$OUTPUT_DIR" \
        SOFIA_WINDOWS_JOBS="${SOFIA_WINDOWS_JOBS:-8}" SOFIA_BLOOD_PK3="$BLOOD_PK3" \
        FFMPEG_WINDOWS_DIR="$FFMPEG_DIR" \
        bash "$ROOT/build-windows.sh" --inside-distrobox
fi

for cmd in make x86_64-w64-mingw32-gcc x86_64-w64-mingw32-g++ \
           x86_64-w64-mingw32-windres x86_64-w64-mingw32-objdump glslc python3 zip unzip; do
    command -v "$cmd" >/dev/null || { echo "Missing required tool: $cmd" >&2; exit 1; }
done
[[ -f "$BLOOD_PK3" ]] || { echo "Missing Sofia blood PK3: $BLOOD_PK3 (set SOFIA_BLOOD_PK3)" >&2; exit 1; }
unzip -tq "$BLOOD_PK3" >/dev/null
for file in include/libavcodec/avcodec.h lib/libavcodec.dll.a lib/libavformat.dll.a \
            lib/libavutil.dll.a lib/libswscale.dll.a lib/libswresample.dll.a LICENSE.txt; do
    [[ -f "$FFMPEG_DIR/$file" ]] || { echo "Missing FFmpeg SDK file: $FFMPEG_DIR/$file (set FFMPEG_WINDOWS_DIR)" >&2; exit 1; }
done
if [[ "$ROOT" == *" "* || "$BUILD_DIR" == *" "* || "$FFMPEG_DIR" == *" "* ]]; then
    echo "RealRTCW's Makefile requires source, build, and FFmpeg SDK paths without spaces." >&2
    exit 1
fi

mkdir -p "$BUILD_DIR" "$OUTPUT_DIR"
BUILD_DIR="$(cd "$BUILD_DIR" && pwd)"
OUTPUT_DIR="$(cd "$OUTPUT_DIR" && pwd)"
FFMPEG_DIR="$(cd "$FFMPEG_DIR" && pwd)"
archive="$OUTPUT_DIR/RealRTCW-Sofia-Windows-x64.zip"
[[ ! -e "$archive" ]] || { echo "Refusing to overwrite $archive" >&2; exit 1; }

make -C "$ROOT" --jobs "${SOFIA_WINDOWS_JOBS:-8}" \
    PLATFORM=mingw32 ARCH=x86_64 CC=x86_64-w64-mingw32-gcc \
    CXX=x86_64-w64-mingw32-g++ WINDRES=x86_64-w64-mingw32-windres \
    BUILD_DIR="$BUILD_DIR" \
    "CFLAGS=-DSOFIA_WINDOWS_PORTABLE=1 -I$FFMPEG_DIR/include" \
    "LDFLAGS=-L$FFMPEG_DIR/lib -mwindows -static -static-libgcc -static-libstdc++"

bin="$BUILD_DIR/release-mingw32-x86_64-nosteam"
stage="$(mktemp -d "$BUILD_DIR/package.XXXXXXXX")"
mkdir -p "$stage/main" "$stage/licenses"
for binary in RealRTCW.x64.exe renderer_sp_opengl1_x64.dll renderer_sp_vulkan_x64.dll SDL3.dll OpenAL64.dll; do
    cp "$bin/$binary" "$stage/"
done
for module in cgame_sp_x64.dll qagame_sp_x64.dll ui_sp_x64.dll; do
    cp "$bin/main/$module" "$stage/main/"
done
shopt -s nullglob
ffmpeg_dlls=("$FFMPEG_DIR"/bin/*.dll)
((${#ffmpeg_dlls[@]} > 0)) || { echo "Missing FFmpeg runtime DLLs in $FFMPEG_DIR/bin" >&2; exit 1; }
cp "${ffmpeg_dlls[@]}" "$stage/"
for dll in $(x86_64-w64-mingw32-objdump -p "$stage/RealRTCW.x64.exe" |
             awk '/DLL Name: (avcodec-|avformat-|avutil-|swscale-|swresample-)/ {print $3}'); do
    [[ -f "$stage/$dll" ]] || { echo "Missing required FFmpeg DLL: $dll" >&2; exit 1; }
done
cp "$BLOOD_PK3" "$stage/main/zzzz_sofia_blood.pk3"
cp "$ROOT/COPYING.txt" "$stage/licenses/RealRTCW-GPL.txt"
cp "$FFMPEG_DIR/LICENSE.txt" "$stage/licenses/FFmpeg.txt"
cp /usr/share/licenses/mingw64-SDL3/LICENSE.txt "$stage/licenses/SDL3.txt"
cp /usr/share/licenses/mingw64-openal-soft/COPYING "$stage/licenses/OpenAL-Soft.txt"
cp /usr/share/licenses/mingw64-libgcc/COPYING.RUNTIME "$stage/licenses/GCC-Runtime.txt"
cp /usr/share/licenses/mingw64-winpthreads/COPYING "$stage/licenses/winpthreads.txt"
cat > "$stage/PORTABLE.txt" <<'EOF'
RealRTCW Sofia Edition: Windows x64 portable build

Extract into a writable RealRTCW game directory containing your legally
obtained game data. Original game PK3s are not included. The Sofia blood
PK3 is included in main/. Launch RealRTCW.x64.exe from this directory.
Sofia and game configuration files, saves, and downloaded PK3s are
written inside this directory (normally main/ or the active mod folder),
not Documents or AppData. Configuration files are created when needed.
EOF
(cd "$stage" && zip -qr "$archive" .)
unzip -tq "$archive" >/dev/null
echo "Portable ZIP: $archive"
echo "Packaging files retained in $stage"
