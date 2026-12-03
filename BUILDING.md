# Building Wolf4SDL-mlook

Wolf4SDL-mlook needs [SDL3](https://www.libsdl.org) (3.2 or newer; 3.4 or
newer gives the sharpest scaling) and a C++ compiler. SDL_mixer is **not**
needed.

Before building, choose the game version in `version.h`. By default it builds
for *Wolfenstein 3D v1.4 full GT/ID/Activision* (`.WL6` files). For example,
for the shareware v1.4 data (`.WL1` files) enable `CARMACIZED` and `UPLOAD`
and disable `GOODTIMES`. The comment in `version.h` lists all combinations.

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

With CMake:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

The executable is `build/wolf3d`.

Or with the Makefile (uses `pkg-config sdl3`):

```sh
make -j
```

The executable is `./wolf3d`. `make install` copies it to `/usr/local/bin`.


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
3. Open *Developer PowerShell for VS 2022*, go to the source folder and run:

   ```bat
   cmake -S . -B build -DCMAKE_PREFIX_PATH=C:\libs\SDL3-3.4.8
   cmake --build build --config Release
   ```

   For a 32-bit build add `-A Win32` to the first command.
4. The game is in `build\Release\wolf3d.exe` (with `SDL3.dll` next to it).

You can also open the source folder directly in Visual Studio
(*File > Open > Folder*); set `CMAKE_PREFIX_PATH` in the CMake settings.

### Option B: MSYS2 (MinGW-w64)

1. Install [MSYS2](https://www.msys2.org) and open the *MSYS2 UCRT64* shell.
2. Install the tools and SDL3:

   ```sh
   pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja mingw-w64-ucrt-x86_64-sdl3
   ```

3. Build:

   ```sh
   cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
   cmake --build build
   ```

4. The game is `build/wolf3d.exe` with `SDL3.dll` next to it. The C/C++
   runtime is linked statically, so no other DLLs are needed.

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
cmake -S . -B build-win64 -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_SYSTEM_NAME=Windows -DCMAKE_SYSTEM_PROCESSOR=x86_64 \
    -DCMAKE_CXX_COMPILER=x86_64-w64-mingw32-g++ \
    -DCMAKE_PREFIX_PATH=$PWD/SDL3-3.4.8
cmake --build build-win64 -j
```

With llvm-mingw use `x86_64-w64-mingw32-clang++` as the compiler. The result
is `build-win64/wolf3d.exe` plus `build-win64/SDL3.dll`.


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
