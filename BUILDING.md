# Building Wolf4SDL-mlook

Wolf4SDL-mlook needs [SDL3](https://www.libsdl.org) (3.2 or newer; 3.4 or
newer gives the sharpest scaling) and a C++ compiler. SDL_mixer is **not**
needed.

## Quick start: the build scripts

The easiest way is the build script. It asks which game to build (or takes
it as argument) and puts the finished programs into the folder `bin`:

```sh
./build.sh              # Linux, BSD, MSYS2: asks which game to build
./build.sh sod          # Spear of Destiny
./build.sh wl6 sod      # Wolfenstein 3D and Spear of Destiny
./build.sh all          # all four versions
./build.sh --help       # all options (--make, --cmake, --debug, --clean, --winxp)
```

`./build.sh sod --winxp` cross-compiles 32-bit Windows programs that also
run on Windows XP, see [Windows XP](#windows-xp).

On Windows with Visual Studio, use `build.bat` the same way from the
*Developer Command Prompt for VS*, after telling it where SDL3 is (see
[Option A](#option-a-visual-studio-2022-or-newer)):

```bat
set SDL3_DIR=C:\libs\SDL3-3.4.8
build.bat sod
```

The tools and SDL3 have to be installed first, see below for your system.

## Choosing the game

| Game | Data files | `GAME` | Program |
|---|---|---|---|
| Wolfenstein 3D (registered) | `*.WL6` | `wl6` | `wolf3d` |
| Wolfenstein 3D shareware | `*.WL1` | `wl1` | `wolf3d-shareware` |
| Spear of Destiny, and its mission disks (start with `--mission 2` or `3`) | `*.SOD` | `sod` | `spear` |
| Spear of Destiny demo | `*.SDM` | `sdm` | `spear-demo` |

When building by hand, pass the game with `GAME`:

```sh
make GAME=sod                                   # -> ./spear
cmake -S . -B build-sod -DGAME=sod -DCMAKE_BUILD_TYPE=Release
cmake --build build-sod                         # -> build-sod/spear
```

With make, each game keeps its object files in its own folder
(`obj/<game>`), so you can switch between games without `make clean`. With
CMake, use one build folder per game. `make DEBUG=1` (or
`-DCMAKE_BUILD_TYPE=Debug`) makes a debug build; with make it's named with
`-debug` at the end, e.g. `spear-debug`.

Without `GAME`, the version chosen in `version.h` is built (by default
Wolfenstein 3D registered). `version.h` also lists the older versions (e.g.
Apogee v1.1/v1.2 or shareware v1.0) that have no `GAME` name.

After building, copy the game data files (`*.WL6`, `*.WL1`, `*.SOD`, ...) into
the same folder as the executable and start it from there.

Useful keys: **Alt+Enter** switches between fullscreen and window,
**F12** or **Scroll Lock** captures/releases the mouse in a window.
Start with `--windowed` to start in a window, `--help` lists all options.


## Linux

### 1. Install the tools and SDL3

| Distribution | Command |
|---|---|
| Arch Linux / Omarchy | `sudo pacman -S --needed base-devel cmake sdl3` |
| Fedora (42 or newer) | `sudo dnf install gcc-c++ make cmake SDL3-devel` |
| Debian 13 / Ubuntu 25.04 or newer | `sudo apt install build-essential cmake libsdl3-dev` |

If your distribution has no SDL3 package (for example Slackware or older
releases), build SDL3 from source, see [below](#building-sdl3-from-source).

### 2. Build

Use `./build.sh` (see [Quick start](#quick-start-the-build-scripts)), or by
hand with CMake:

```sh
cmake -S . -B build -DGAME=wl6 -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

The executable is `build/wolf3d`.

Or with the Makefile (uses `pkg-config sdl3`; on the BSDs use `gmake`):

```sh
make -j GAME=wl6
```

The executable is `./wolf3d`. `make install GAME=wl6` copies it to
`/usr/local/bin`.


## Windows

There are three ways. All of them produce `wolf3d.exe`, which needs `SDL3.dll`
in the same folder (CMake copies it into the build folder for you).
To give the game to someone else, copy `wolf3d.exe`, `SDL3.dll` and the data
files into one folder.

### Option A: Visual Studio 2022 (or newer)

1. Install Visual Studio with the *Desktop development with C++* workload
   (it includes CMake).
2. Download `SDL3-devel-<version>-VC.zip` from the
   [SDL releases page](https://github.com/libsdl-org/SDL/releases/latest)
   and extract it, for example to `C:\libs\SDL3-3.4.8`.
3. Open the *Developer Command Prompt for VS 2022*, go to the source folder
   and run:

   ```bat
   set SDL3_DIR=C:\libs\SDL3-3.4.8
   build.bat
   ```

   The programs and `SDL3.dll` end up in the folder `bin`. Or by hand:

   ```bat
   cmake -S . -B build -DGAME=wl6 -DCMAKE_PREFIX_PATH=C:\libs\SDL3-3.4.8
   cmake --build build --config Release
   ```

   For a 32-bit build add `-A Win32` to the first command.
4. Built by hand, the game is in `build\Release\wolf3d.exe` (with `SDL3.dll`
   next to it).

You can also open the source folder directly in Visual Studio
(*File > Open > Folder*); set `CMAKE_PREFIX_PATH` in the CMake settings.

### Option B: MSYS2 (MinGW-w64)

1. Install [MSYS2](https://www.msys2.org) and open the *MSYS2 UCRT64* shell.
2. Install the tools and SDL3:

   ```sh
   pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja mingw-w64-ucrt-x86_64-sdl3
   ```

3. Build with `./build.sh` (the programs and `SDL3.dll` end up in `bin`), or
   by hand:

   ```sh
   cmake -S . -B build -G Ninja -DGAME=wl6 -DCMAKE_BUILD_TYPE=Release
   cmake --build build
   ```

4. Built by hand, the game is `build/wolf3d.exe` with `SDL3.dll` next to it.
   The C/C++ runtime is linked statically, so no other DLLs are needed.

### Option C: Cross-compiling from Linux

You need a MinGW-w64 cross compiler, for example
[llvm-mingw](https://github.com/mstorsjo/llvm-mingw/releases) or your
distribution's package (`mingw-w64-gcc` on Arch, `mingw64-gcc-c++` on Fedora,
`g++-mingw-w64-x86-64` on Debian/Ubuntu), and the official SDL3 MinGW package:

```sh
# SDL3 for MinGW (contains both 32 and 64-bit versions)
wget https://github.com/libsdl-org/SDL/releases/download/release-3.4.8/SDL3-devel-3.4.8-mingw.tar.gz
tar xf SDL3-devel-3.4.8-mingw.tar.gz

# 64-bit build (use i686 instead of x86_64 for 32-bit)
cmake -S . -B build-win64 -DGAME=wl6 -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_SYSTEM_NAME=Windows -DCMAKE_SYSTEM_PROCESSOR=x86_64 \
    -DCMAKE_CXX_COMPILER=x86_64-w64-mingw32-g++ \
    -DCMAKE_PREFIX_PATH=$PWD/SDL3-3.4.8
cmake --build build-win64 -j
```

With llvm-mingw use `x86_64-w64-mingw32-clang++` as the compiler. The result
is `build-win64/wolf3d.exe` plus `build-win64/SDL3.dll`.


### Windows XP

The game also runs on Windows XP (32-bit, and XP x64), but only if it is
built with a MinGW toolchain that uses the old `msvcrt.dll` C runtime. Most
current toolchains (MSYS2 UCRT64, the "ucrt" llvm-mingw, Visual Studio) use
the newer UCRT, which XP doesn't have: the program then complains about
missing `api-ms-win-crt-*.dll` files. CMake tells you which runtime your
toolchain uses:

```
-- Windows C runtime: msvcrt.dll (the program also runs on Windows XP)
```

The easiest way is `build.sh` (on Linux, or in MSYS2 on Windows). You need:

- the "msvcrt" variant of [llvm-mingw](https://github.com/mstorsjo/llvm-mingw/releases),
  e.g. `llvm-mingw-20251202-msvcrt-ubuntu-22.04-x86_64.tar.xz` (there are
  also versions that run on Windows)
- the SDL3 MinGW package `SDL3-devel-<version>-mingw.tar.gz` from the
  [SDL releases page](https://github.com/libsdl-org/SDL/releases), extracted
  into the source folder or anywhere else

```sh
WINXP_CXX=/path/to/llvm-mingw-msvcrt/bin/i686-w64-mingw32-clang++ \
SDL3_MINGW=/path/to/SDL3-3.4.8 ./build.sh wl6 sod --winxp
```

The programs and `SDL3.dll` end up in `bin/winxp`. Without `WINXP_CXX` the
script uses `i686-w64-mingw32-clang++` or `i686-w64-mingw32-g++` from the
`PATH`; without `SDL3_MINGW` it looks for an `SDL3-*` folder in the source
folder. It stops with a message if the compiler uses the UCRT runtime.

Or by hand with CMake:

```sh
cmake -S . -B build-xp -DGAME=wl6 -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_SYSTEM_NAME=Windows -DCMAKE_SYSTEM_PROCESSOR=i686 \
    -DCMAKE_CXX_COMPILER=/path/to/llvm-mingw-msvcrt/bin/i686-w64-mingw32-clang++ \
    -DCMAKE_PREFIX_PATH=$PWD/SDL3-3.4.8
cmake --build build-xp -j
```

Use the 32-bit `SDL3.dll` of the official SDL3 MinGW package (it also uses
`msvcrt.dll`); CMake copies it next to `wolf3d.exe`. The CMake build marks
the program as running on Windows XP, so XP doesn't reject it as "not a
valid Win32 application".

On XP, SDL3 uses DirectSound for sound and Direct3D 9 (or software
rendering) for the picture, so DirectX 9.0c should be installed.

## Building SDL3 from source

If your system has no SDL3 package, build it into your home folder:

```sh
git clone --depth 1 --branch release-3.4.8 https://github.com/libsdl-org/SDL.git SDL3-src
cmake -S SDL3-src -B SDL3-build -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=$HOME/.local
cmake --build SDL3-build -j
cmake --install SDL3-build
```

SDL picks the video/audio backends that it finds headers for, so install the
development packages for X11/Wayland and ALSA/PulseAudio/PipeWire first (see
SDL's `docs/README-linux.md`).

Then build the game with:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=$HOME/.local
cmake --build build -j
```

or `PKG_CONFIG_PATH=$HOME/.local/lib/pkgconfig make -j` (on some systems the
folder is `lib64`). If the game can't find `libSDL3.so.0` when started, run
it with `LD_LIBRARY_PATH=$HOME/.local/lib`.


## Notes on the port

- Key bindings are stored as SDL3 scancodes (physical key positions, so WASD
  stays WASD on any keyboard layout). A `config.*` file written by the old
  SDL 1.2 version is still read, but its key bindings are reset to the
  defaults once.
- The `--bits` option was removed: the game always renders 8-bit and SDL
  converts it to whatever the display needs.
- Errors (for example missing data files) are shown in a message box on
  Windows, because the Windows build has no console window.
