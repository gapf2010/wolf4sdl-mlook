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
#   -h, --help   show this help
#
# If SDL3 is installed in a non-standard place, set CMAKE_PREFIX_PATH (for
# CMake) or PKG_CONFIG_PATH (for make) before running this script.

set -e

cd "$(dirname "$0")"

usage()
{
    sed -n '3,28s/^# \{0,1\}//p' "$0"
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

for arg in "$@"; do
    case "$arg" in
        wl6|wl1|sod|sdm) games="$games $arg" ;;
        all)             games="wl6 wl1 sod sdm" ;;
        --cmake)         tool=cmake ;;
        --make)          tool=make ;;
        --debug)         debug=1 ;;
        --clean)         clean=1 ;;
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

mkdir -p bin

suffix=""
[ $debug = 1 ] && suffix="-debug"

for game in $games; do
    base=$(binary_name "$game")
    name="$base$suffix"
    echo "=== Building $name ($game) with $tool"

    if [ "$tool" = cmake ]; then
        if [ $debug = 1 ]; then
            dir="build-$game-debug"; type=Debug
        else
            dir="build-$game"; type=Release
        fi
        [ $clean = 1 ] && rm -rf "$dir"
        cmake -S . -B "$dir" -DGAME="$game" -DCMAKE_BUILD_TYPE="$type"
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
            *.exe) cp -f "$exe" "bin/$name.exe" ;;
            *)     cp -f "$exe" "bin/$name" ;;
        esac
        # On Windows (MSYS2) copy SDL3.dll too
        [ -f "$(dirname "$exe")/SDL3.dll" ] && cp -f "$(dirname "$exe")/SDL3.dll" bin/
    else
        if [ $debug = 1 ]; then
            objdir="obj/$game-debug"
        else
            objdir="obj/$game"
        fi
        [ $clean = 1 ] && rm -rf "$objdir" "$name"
        $makecmd -j "$jobs" GAME="$game" DEBUG="$debug"
        cp -f "$name" bin/
    fi
done

echo
echo "Done. Built:"
for game in $games; do
    name="$(binary_name "$game")$suffix"
    for f in "bin/$name" "bin/$name.exe"; do
        [ -f "$f" ] && echo "  $f"
    done
done
echo "Copy the game data files next to the program (or the program next to them)."
