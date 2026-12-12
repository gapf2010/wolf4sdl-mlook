This is the README file for Wolf4SDL-mlook. (https://github.com/gapf2010/wolf4sdl-mlook)
It's based on Wolf4SDL 1.6 (https://github.com/lazd/wolf4sdl)

Changelog:

Version 0.3.0

- The picture always keeps a 4:3 aspect ratio. In fullscreen the game uses
  the desktop resolution and adds black bars on widescreen displays;
  windowed mode opens a 4:3 window (640x480 for the default 640x400).
- Ported from SDL 1.2 + SDL_mixer to SDL3. The window can be resized and
  Alt+Enter toggles fullscreen. See BUILDING.md for building instructions.
- Removed the Dreamcast and GP2X ports.
- Portable savegame format (works with 32 and 64-bit builds of any
  compiler). Old savegames are not loaded anymore;
  tools/convert-savegame.py converts them.
- Choose the game when building (make GAME=sod, cmake -DGAME=sod) and
  build scripts build.sh / build.bat.
- --help shows the right program name and version (on Windows in a
  message box).

Version 0.1

- Initial release
- Mouselook added
- Always Run added
