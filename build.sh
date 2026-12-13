#!/bin/sh
#
# Builds Wolfenstein 3D and/or Spear of Destiny. The finished programs are
# copied into the folder "bin".
#
#   ./build.sh                 asks which game to build
#   ./build.sh sod             builds Spear of Destiny
#   ./build.sh wl6 sod         builds both
#   ./build.sh all             builds all four versions
#
# Games:
#   wl6   Wolfenstein 3D registered (.WL6 files)          -> bin/wolf3d
#   wl1   Wolfenstein 3D shareware (.WL1 files)           -> bin/wolf3d-shareware
#   sod   Spear of Destiny (.SOD files, also the mission disks) -> bin/spear
#   sdm   Spear of Destiny demo (.SDM files)              -> bin/spear-demo
#
# Options:
#   --cmake      build with CMake (default if CMake is installed)
#   --make       build with make
#   --debug      debug build (no optimization, with debug information),
#                named with -debug at the end, e.g. bin/spear-debug
#   --clean      delete the previous build of the game first
#   --winxp      cross-compile 32-bit Windows programs that also run on
#                Windows XP, into bin/winxp (see below)
#   -h, --help   show this help
#
# If SDL3 is installed in a non-standard place, set CMAKE_PREFIX_PATH (for
# CMake) or PKG_CONFIG_PATH (for make) before running this script.
#
# --winxp needs CMake, a 32-bit MinGW cross compiler that uses msvcrt.dll
# (e.g. the "msvcrt" llvm-mingw) and the SDL3 MinGW development package:
#   WINXP_CXX    the compiler; default: i686-w64-mingw32-clang++ or
#                i686-w64-mingw32-g++ from PATH
#   SDL3_MINGW   folder of the extracted SDL3-devel-*-mingw package; default:
#                an SDL3-* folder in the source folder
# Example:
#   WINXP_CXX=~/llvm-mingw-msvcrt/bin/i686-w64-mingw32-clang++ \
#   SDL3_MINGW=~/SDL3-3.4.8 ./build.sh wl6 sod --winxp

set -e

cd "$(dirname "$0")"

usage()
{
    sed -n '3,42s/^# \{0,1\}//p' "$0"
}

binary_name()
{
    case "$1" in
        wl6) echo wolf3d ;;
        wl1) echo wolf3d-shareware ;;
        sod) echo spear ;;
        sdm) echo spear-demo ;;
    esac
}

# ---------------------------------------------------------------------------
# Arguments
# ---------------------------------------------------------------------------

games=""
tool=""
debug=0
clean=0
winxp=0

for arg in "$@"; do
    case "$arg" in
        wl6|wl1|sod|sdm) games="$games $arg" ;;
        all)             games="wl6 wl1 sod sdm" ;;
        --cmake)         tool=cmake ;;
        --make)          tool=make ;;
        --debug)         debug=1 ;;
        --clean)         clean=1 ;;
        --winxp)         winxp=1 ;;
        -h|--help)       usage; exit 0 ;;
        *)
            echo "Unknown argument: $arg" >&2
            echo "Use one of: wl6 wl1 sod sdm all, or --help" >&2
            exit 1 ;;
    esac
done

if [ -z "$games" ]; then
    if [ ! -t 0 ]; then
        usage
        exit 1
    fi
    echo "Which game do you want to build?"
    echo "  1) Wolfenstein 3D (registered, .WL6)"
    echo "  2) Wolfenstein 3D shareware (.WL1)"
    echo "  3) Spear of Destiny (.SOD, also the mission disks)"
    echo "  4) Spear of Destiny demo (.SDM)"
    echo "  5) Wolfenstein 3D and Spear of Destiny (1 and 3)"
    echo "  6) All of them"
    printf "Choice [1-6]: "
    read -r choice
    case "$choice" in
        1) games="wl6" ;;
        2) games="wl1" ;;
        3) games="sod" ;;
        4) games="sdm" ;;
        5) games="wl6 sod" ;;
        6) games="wl6 wl1 sod sdm" ;;
        *) echo "Invalid choice." >&2; exit 1 ;;
    esac
fi

# ---------------------------------------------------------------------------
# Tools
# ---------------------------------------------------------------------------

if [ $winxp = 1 ]; then
    if [ "$tool" = make ]; then
        echo "--winxp only works with CMake." >&2
        exit 1
    fi
    tool=cmake

    if [ -z "$WINXP_CXX" ]; then
        for c in i686-w64-mingw32-clang++ i686-w64-mingw32-g++; do
            if command -v "$c" >/dev/null 2>&1; then WINXP_CXX="$c"; break; fi
        done
    fi
    if [ -z "$WINXP_CXX" ]; then
        echo "No 32-bit MinGW compiler found for --winxp. Set WINXP_CXX, e.g.:" >&2
        echo "  WINXP_CXX=/path/to/llvm-mingw-msvcrt/bin/i686-w64-mingw32-clang++" >&2
        exit 1
    fi

    if [ -z "$SDL3_MINGW" ]; then
        for d in SDL3-*/; do
            if [ -d "${d}i686-w64-mingw32" ]; then SDL3_MINGW="${d%/}"; fi
        done
    fi
    if [ -z "$SDL3_MINGW" ] || [ ! -d "$SDL3_MINGW/i686-w64-mingw32" ]; then
        echo "The SDL3 MinGW package was not found for --winxp. Download" >&2
        echo "SDL3-devel-<version>-mingw.tar.gz from https://github.com/libsdl-org/SDL/releases," >&2
        echo "extract it and set SDL3_MINGW to its folder (or extract it here)." >&2
        exit 1
    fi
    # CMake needs absolute paths
    SDL3_MINGW=$(cd "$SDL3_MINGW" && pwd)
fi

if [ -z "$tool" ]; then
    if command -v cmake >/dev/null 2>&1; then tool=cmake; else tool=make; fi
fi

if [ "$tool" = make ]; then
    # The Makefile needs GNU make (called gmake on the BSDs)
    if command -v gmake >/dev/null 2>&1; then
        makecmd=gmake
    elif make --version 2>/dev/null | grep -q GNU; then
        makecmd=make
    else
        echo "GNU make is needed (install gmake), or use --cmake." >&2
        exit 1
    fi
elif ! command -v cmake >/dev/null 2>&1; then
    echo "CMake is not installed, use --make." >&2
    exit 1
fi

jobs=$(nproc 2>/dev/null || sysctl -n hw.ncpu 2>/dev/null || echo 2)

# ---------------------------------------------------------------------------
# Build
# ---------------------------------------------------------------------------

outdir=bin
[ $winxp = 1 ] && outdir=bin/winxp
mkdir -p "$outdir"

suffix=""
[ $debug = 1 ] && suffix="-debug"

for game in $games; do
    base=$(binary_name "$game")
    name="$base$suffix"
    if [ $winxp = 1 ]; then
        echo "=== Building $name ($game) for Windows XP and newer (32-bit)"
    else
        echo "=== Building $name ($game) with $tool"
    fi

    if [ "$tool" = cmake ]; then
        dir="build-$game"
        [ $winxp = 1 ] && dir="$dir-winxp"
        if [ $debug = 1 ]; then
            dir="$dir-debug"; type=Debug
        else
            type=Release
        fi
        [ $clean = 1 ] && rm -rf "$dir"
        if [ $winxp = 1 ]; then
            cmake -S . -B "$dir" -DGAME="$game" -DCMAKE_BUILD_TYPE="$type" \
                -DCMAKE_SYSTEM_NAME=Windows -DCMAKE_SYSTEM_PROCESSOR=i686 \
                -DCMAKE_CXX_COMPILER="$WINXP_CXX" -DCMAKE_PREFIX_PATH="$SDL3_MINGW"
            # A toolchain for the newer UCRT would produce programs that don't
            # start on Windows XP
            if ! grep -q '^WOLF_MINGW_MSVCRT:INTERNAL=1' "$dir/CMakeCache.txt"; then
                echo "$WINXP_CXX uses the UCRT C runtime, the programs would not run on" >&2
                echo "Windows XP. Use a toolchain for msvcrt.dll, e.g. the \"msvcrt\" llvm-mingw." >&2
                exit 1
            fi
        else
            cmake -S . -B "$dir" -DGAME="$game" -DCMAKE_BUILD_TYPE="$type"
        fi
        cmake --build "$dir" -j "$jobs"

        # The executable ends up in the build folder (or a subfolder of it
        # with multi-configuration generators)
        exe=""
        for f in "$dir/$base" "$dir/$base.exe" "$dir/$type/$base.exe"; do
            [ -f "$f" ] && exe="$f" && break
        done
        if [ -z "$exe" ]; then
            echo "Could not find the built executable in $dir" >&2
            exit 1
        fi
        case "$exe" in
            *.exe) cp -f "$exe" "$outdir/$name.exe" ;;
            *)     cp -f "$exe" "$outdir/$name" ;;
        esac
        # On Windows copy SDL3.dll too
        [ -f "$(dirname "$exe")/SDL3.dll" ] && cp -f "$(dirname "$exe")/SDL3.dll" "$outdir/"
    else
        if [ $debug = 1 ]; then
            objdir="obj/$game-debug"
        else
            objdir="obj/$game"
        fi
        [ $clean = 1 ] && rm -rf "$objdir" "$name"
        $makecmd -j "$jobs" GAME="$game" DEBUG="$debug"
        cp -f "$name" "$outdir/"
    fi
done

echo
echo "Done. Built:"
for game in $games; do
    name="$(binary_name "$game")$suffix"
    for f in "$outdir/$name" "$outdir/$name.exe"; do
        [ -f "$f" ] && echo "  $f"
    done
done
echo "Copy the game data files next to the program (or the program next to them)."
