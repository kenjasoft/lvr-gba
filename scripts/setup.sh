#!/usr/bin/env bash
#
# Set up a local, self-contained GBA development environment for LvR.
#
# Everything is installed into ./.toolchain (gitignored). Nothing is installed
# system-wide and no sudo is needed. Re-running the script is safe: finished
# steps are skipped.
#
#   scripts/setup.sh             toolchain + tonclib + gbafix (enough for `make`)
#   scripts/setup.sh --regress   also builds mGBA for the regression harness
#
# What gets installed:
#   .toolchain/arm-gnu-toolchain   Arm GNU Toolchain (arm-none-eabi-gcc + newlib)
#   .toolchain/tonc                tonclib 1.4.x (from Cearn's tonc-code archive),
#                                  built from source with the toolchain above
#   .toolchain/gba                 devkitPro gba_crt0 + gba_cart.ld + glue
#   .toolchain/bin/gbafix          ROM header fixer (devkitPro gba-tools)
#   .toolchain/mgba                libmgba + headers (only with --regress)
#
# devkitPro's own package server cannot be scripted reliably, so the toolchain
# is assembled from the upstream sources instead.

set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
TC="$ROOT/.toolchain"
DL="$TC/downloads"
SRC="$TC/src"

WITH_REGRESS=0
for arg in "$@"; do
    case "$arg" in
        --regress) WITH_REGRESS=1 ;;
        -h|--help) sed -n '2,22p' "$0"; exit 0 ;;
        *) echo "unknown option: $arg" >&2; exit 1 ;;
    esac
done

# --- Pinned versions ----------------------------------------------------------

ARM_VER="14.2.rel1"
case "$(uname -s)-$(uname -m)" in
    Darwin-arm64)  ARM_HOST="darwin-arm64";  ARM_SHA="c7c78ffab9bebfce91d99d3c24da6bf4b81c01e16cf551eb2ff9f25b9e0a3818" ;;
    Darwin-x86_64) ARM_HOST="darwin-x86_64"; ARM_SHA="" ;;
    Linux-x86_64)  ARM_HOST="x86_64";        ARM_SHA="" ;;
    Linux-aarch64) ARM_HOST="aarch64";       ARM_SHA="" ;;
    *) echo "unsupported host: $(uname -s)-$(uname -m)" >&2; exit 1 ;;
esac
ARM_TARBALL="arm-gnu-toolchain-$ARM_VER-$ARM_HOST-arm-none-eabi.tar.xz"
ARM_URL="https://developer.arm.com/-/media/Files/downloads/gnu/$ARM_VER/binrel/$ARM_TARBALL"

TONC_URL="https://www.coranac.com/files/tonc-code.zip"
TONC_SHA="7073fe253882773d84a5928d1c0f9dc0cf98fce7fc6478770c45a59992771b86"

CRTLS_REPO="https://github.com/devkitPro/devkitarm-crtls.git"
CRTLS_REV="1c0c10257c44bbb5a433453bb6bba91582825492"
GBATOOLS_REPO="https://github.com/devkitPro/gba-tools.git"
GBATOOLS_REV="054d507f90d32784274b6cf7e03f1c43d02d7a57"
MGBA_REPO="https://github.com/mgba-emu/mgba.git"
MGBA_REV="0.10.5"

# --- Helpers ------------------------------------------------------------------

log() { printf '\033[1m==> %s\033[0m\n' "$*"; }

sha256() { shasum -a 256 "$1" | cut -d' ' -f1; }

fetch() {   # fetch <url> <file> [sha256]
    local url="$1" out="$DL/$2" sum="${3:-}"
    mkdir -p "$DL"
    if [ ! -f "$out" ]; then
        log "Downloading $2"
        curl -fsSL --retry 3 -o "$out.part" "$url"
        mv "$out.part" "$out"
    fi
    if [ -n "$sum" ] && [ "$(sha256 "$out")" != "$sum" ]; then
        echo "checksum mismatch for $out" >&2
        exit 1
    fi
}

checkout() {   # checkout <repo> <rev> <dir>
    local repo="$1" rev="$2" dir="$SRC/$3"
    if [ ! -d "$dir/.git" ]; then
        log "Cloning $3"
        git clone -q "$repo" "$dir"
    fi
    git -C "$dir" -c advice.detachedHead=false checkout -q "$rev"
}

mkdir -p "$TC" "$SRC" "$TC/bin"

# --- 1. Arm GNU Toolchain -----------------------------------------------------

GCC_DIR="$TC/arm-gnu-toolchain"
if [ ! -x "$GCC_DIR/bin/arm-none-eabi-gcc" ]; then
    fetch "$ARM_URL" "$ARM_TARBALL" "$ARM_SHA"
    log "Extracting Arm GNU Toolchain $ARM_VER"
    rm -rf "$GCC_DIR" "$TC/arm-gnu-toolchain-$ARM_VER-$ARM_HOST-arm-none-eabi"
    tar -xf "$DL/$ARM_TARBALL" -C "$TC"
    mv "$TC/arm-gnu-toolchain-$ARM_VER-$ARM_HOST-arm-none-eabi" "$GCC_DIR"
fi
export PATH="$GCC_DIR/bin:$PATH"
CC=arm-none-eabi-gcc
AR=arm-none-eabi-ar

# --- 2. GBA startup code, linker script and newlib glue -----------------------

GBA_DIR="$TC/gba"
if [ ! -f "$GBA_DIR/libgbasys.a" ] || [ "$ROOT/tools/toolchain/gba_sys.c" -nt "$GBA_DIR/libgbasys.a" ] \
        || [ "$ROOT/tools/toolchain/gba.specs" -nt "$GBA_DIR/gba.specs" ]; then
    checkout "$CRTLS_REPO" "$CRTLS_REV" devkitarm-crtls
    log "Building GBA startup files"
    mkdir -p "$GBA_DIR"
    $CC -mcpu=arm7tdmi -x assembler-with-cpp -c "$SRC/devkitarm-crtls/gba_crt0.s" -o "$GBA_DIR/gba_crt0.o"
    cp "$SRC/devkitarm-crtls/gba_cart.ld" "$GBA_DIR/"
    cp "$ROOT/tools/toolchain/gba.specs" "$GBA_DIR/"
    $CC -mcpu=arm7tdmi -mthumb -O2 -c "$ROOT/tools/toolchain/gba_sys.c" -o "$GBA_DIR/gba_sys.o"
    rm -f "$GBA_DIR/libgbasys.a"
    $AR -crs "$GBA_DIR/libgbasys.a" "$GBA_DIR/gba_sys.o"
fi

# --- 3. tonclib ---------------------------------------------------------------

TONC_DIR="$TC/tonc"
if [ ! -f "$TONC_DIR/lib/libtonc.a" ]; then
    fetch "$TONC_URL" tonc-code.zip "$TONC_SHA"
    log "Building tonclib from source"
    rm -rf "$SRC/tonc-code"
    mkdir -p "$SRC/tonc-code"
    unzip -q "$DL/tonc-code.zip" -d "$SRC/tonc-code"
    lib="$SRC/tonc-code/code/tonclib"
    obj="$SRC/tonc-code/obj"
    mkdir -p "$obj" "$TONC_DIR/lib"
    flags="-mcpu=arm7tdmi -mthumb-interwork -O2 -Wall -fno-strict-aliasing -I$lib/include"
    for f in "$lib"/src/*.c "$lib"/src/tte/*.c "$lib"/src/pre1.3/*.c; do
        # tte_iohook.c hooks stdio through devkitARM's libsysbase; LvR does not use it.
        case "$f" in */tte_iohook.c) continue ;; esac
        $CC $flags -mthumb -w -c "$f" -o "$obj/$(basename "${f%.*}").o"
    done
    for f in "$lib"/asm/*.s "$lib"/src/font/*.s "$lib"/src/tte/*.s "$lib"/src/pre1.3/*.s; do
        $CC $flags -x assembler-with-cpp -c "$f" -o "$obj/$(basename "${f%.*}").o"
    done
    $AR -crs "$TONC_DIR/lib/libtonc.a" "$obj"/*.o
    rm -rf "$TONC_DIR/include"
    cp -R "$lib/include" "$TONC_DIR/include"
fi

# --- 4. gbafix ----------------------------------------------------------------

if [ ! -x "$TC/bin/gbafix" ]; then
    checkout "$GBATOOLS_REPO" "$GBATOOLS_REV" gba-tools
    log "Building gbafix"
    cc -O2 -w -o "$TC/bin/gbafix" "$SRC/gba-tools/src/gbafix.c"
fi

# --- 5. mGBA (regression harness only) ----------------------------------------

if [ "$WITH_REGRESS" = 1 ] && [ ! -f "$TC/mgba/lib/libmgba.a" ]; then
    VENV="$TC/venv"
    if [ ! -x "$VENV/bin/cmake" ]; then
        log "Installing cmake into a local Python venv"
        python3 -m venv "$VENV"
        "$VENV/bin/pip" install -q --upgrade pip
        "$VENV/bin/pip" install -q cmake
    fi
    checkout "$MGBA_REPO" "$MGBA_REV" mgba
    log "Building libmgba $MGBA_REV (headless, static)"
    "$VENV/bin/cmake" -S "$SRC/mgba" -B "$SRC/mgba/build" \
        -DCMAKE_BUILD_TYPE=Release -DCMAKE_POLICY_VERSION_MINIMUM=3.5 \
        -DCMAKE_INSTALL_PREFIX="$TC/mgba" \
        -DBUILD_STATIC=ON -DBUILD_SHARED=OFF \
        -DBUILD_QT=OFF -DBUILD_SDL=OFF -DBUILD_LIBRETRO=OFF \
        -DBUILD_HEADLESS=OFF -DBUILD_PERF=OFF -DBUILD_TEST=OFF -DBUILD_SUITE=OFF \
        -DBUILD_CINEMA=OFF -DBUILD_EXAMPLE=OFF -DBUILD_PYTHON=OFF -DBUILD_GL=OFF -DBUILD_GLES2=OFF -DBUILD_GLES3=OFF \
        -DUSE_FFMPEG=OFF -DUSE_ZLIB=OFF -DUSE_PNG=OFF -DUSE_LIBZIP=OFF -DUSE_MINIZIP=OFF \
        -DUSE_SQLITE3=OFF -DUSE_ELF=OFF -DUSE_LZMA=OFF -DUSE_EDITLINE=OFF -DUSE_EPOXY=OFF \
        -DUSE_DISCORD_RPC=OFF -DUSE_LUA=OFF -DUSE_JSON_C=OFF -DUSE_DEBUGGERS=OFF \
        -DM_CORE_GB=OFF -DENABLE_SCRIPTING=OFF > "$SRC/mgba-cmake.log"
    "$VENV/bin/cmake" --build "$SRC/mgba/build" -j "$(sysctl -n hw.ncpu 2>/dev/null || nproc)" > "$SRC/mgba-build.log"
    "$VENV/bin/cmake" --install "$SRC/mgba/build" > /dev/null
fi

log "Done. Build the game with: make"
