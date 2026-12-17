# Building Renegade for Vita

This fork ports EA's released C&C Renegade source to the PS Vita, with a Linux
build used for debugging. No game data is in this repository. To play, you need
your own copy of the game, and the port reads its `Data` folder at run time.

## Linux (debug build)

The engine assumes 32-bit pointers, so the Linux build is 32-bit.

```sh
sudo apt install build-essential cmake gcc-multilib g++-multilib python3
cmake -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j
cd build && ctest --output-on-failure
```

### Windows (WSL)

Build under WSL2 Ubuntu with the same commands. If the source is on a Windows
drive (`/mnt/c/...`), put the build folder in your Linux home instead:

```sh
cmake -S . -B ~/rfv-build -DCMAKE_BUILD_TYPE=Debug
cmake --build ~/rfv-build -j
cd ~/rfv-build && ctest --output-on-failure
```

CMake can fail with "Operation not permitted" when the build folder is on a
Windows drive, and builds there are much slower. Keeping everything (source
and build) under `~` is fastest.

### Game window (SDL2, 32-bit)

The window, keyboard and mouse use SDL2. The build needs the 32-bit SDL2
library. On Ubuntu 24.04 `libsdl2-dev:i386` can't be installed next to the
64-bit development packages, so install only the 32-bit library and unpack the
headers into `/opt/sdl2-i386`:

```sh
sudo dpkg --add-architecture i386
sudo apt update
sudo apt install libsdl2-2.0-0:i386 libgl1:i386 libgl1-mesa-dri:i386 libgl-dev python3
cd /tmp && apt download libsdl2-dev:i386
sudo dpkg -x libsdl2-dev_*_i386.deb /opt/sdl2-i386
```

CMake looks in `/opt/sdl2-i386/usr` by default (change it with
`-DSDL2_ROOT=...`). It prints `Game window: SDL2` when it finds SDL. If it
doesn't, the game still builds, just without a window. It also prints
`Drawing: OpenGL` when it finds the 32-bit OpenGL library (`libgl1:i386`). On WSL, the window
appears on the Windows desktop through WSLg (Windows 11, or Windows 10 with
WSLg installed).

### Running the game

The repository never contains game data. Point the program at your own
Renegade install, the folder that holds `data/always.dat`:

```sh
~/rfv-build/renegade --data "/mnt/c/Program Files (x86)/.../Renegade"
```

The `RENEGADE_DATA` environment variable works too. With no data,
`renegade` says where it looked and exits.

## What builds today

| Module | State |
|---|---|
| `Code/Platform` | New Win32 compatibility layer: types, timers, threads, wide strings, files that ignore case, `FindFirstFile`, and a registry stored in `registry.ini` |
| `wwdebug`, `wwlib`, `WWMath`, `wwsaveload` | Compile and link on Linux; covered by `tests/core_smoke_test.cpp` |
| `wwbitpack`, `wwutil`, `wwtranslatedb`, `wwnet` | Compile on Linux (network code uses BSD sockets; Westwood Online left out) |
| `ww3d2`, `wwphys`, `WWAudio`, `wwui` | Build and link on Linux. Graphics run on a stand-in Direct3D 8 that keeps textures and settings in memory but draws nothing (`Code/Platform/src/d3d8_device.cpp`); sound runs on a stand-in for Miles (see Sound below). `tests/engine_link_test.cpp` starts the renderer, draws an empty frame and shuts down |
| `Combat` | Builds on Linux (game logic). Input comes from `Code/Platform`'s event queue through `Combat/directinput_port.cpp` |
| `Scripts` | Builds on Linux and is linked into the game; it registers itself as `SCRIPTS.DLL` so the game's `LoadLibrary` calls find it |
| `Commando` | Builds on Linux. `Commando/port_main.cpp` replaces `WINMAIN.CPP` and everything links into one program, `renegade`. It needs your own game files: run `renegade --data <your Renegade folder>` (the folder holding `data/always.dat`). Without them it says so and exits. No window yet |
| Menus | The 111 menu dialogs in `Commando/chat.rc` are converted to C++ data at build time by `Code/Platform/scripts/rc_dialogs.py` and registered at start-up, so `FindResource(..., RT_DIALOG)` finds them. Checked by `tests/menu_resources_test.cpp` |
| Window and input | SDL2 window (`Code/Platform/src/sdl_window.cpp`); keys and mouse become DirectInput codes in the game's input queue. Checked by `tests/window_input_test.cpp` |
| Drawing | `Code/Platform/src/d3d8_gl.cpp` redoes the engine's Direct3D 8 calls with OpenGL's fixed-function pipeline: matrices, lights, fog, blending, alpha test, stencil, texture stages and every texture format the engine uses (DXT decoded on the CPU). Checked by `tests/gl_draw_test.cpp`, which draws shapes and reads the pixels back |
| Menu text | `Code/Platform/src/wwfont_stb.cpp` draws letters with stb_truetype in place of Windows GDI. No fonts ship with the port: it looks for Arial in `RENEGADE_FONTS`, the game data folder (`fonts/`), Windows' own fonts under WSL (`/mnt/c/Windows/Fonts`), then `/usr/share/fonts`, where Liberation Sans (`sudo apt install fonts-liberation`) has the same letter widths as Arial. Checked by `tests/font_render_test.cpp` |
| Sound | `Code/Platform/src/mss_mixer.cpp` stands in for the Miles Sound System: it decodes .wav (PCM and IMA ADPCM) and .mp3 (dr_mp3), mixes every playing sound with volume, pan, speed, loops and 3D distance and direction, and plays the result through SDL audio (`audio_sdl.cpp`). With no sound device, or with `RENEGADE_AUDIO=off`, the same mix runs silently in real time. No reverb or Doppler yet. Checked by `tests/audio_mixer_test.cpp` |
| Gamepad | Twin-stick controls (`Code/Platform/src/ww_gamepad.cpp`): left stick moves, right stick looks, R/R2 fire, L/L2 alternate fire, cross jump, circle crouch, square reload, triangle use, d-pad up/down change weapon, start opens the menu. The pad presses the keys and moves the mouse the way your key bindings expect, so the Vita will use the same code. On PC any controller SDL knows works. Checked by `tests/gamepad_test.cpp` |
| `WWOnline`, `SControl`, `BinkMovie` | Build on Linux. Westwood Online stays switched off (its COM objects can never be created). GameSpy, CD-key checks, the IE web browser and Bink video are not in the source release, so `*_null.cpp` stand-ins make them do nothing; cutscenes are skipped for now |

## PS Vita

See [VITA.md](VITA.md) for the VitaSDK setup, building `Renegade.vpk`, and where your game files go on the Vita.

## Debugging tips

- On a crash the game prints its call stack. Turn an address such as `renegade(+0x1d18fe)` into a source line with `addr2line -f -C -e renegade 0x1d18fe`.
- Failed asserts are logged and the game carries on. Under gdb, the game stops at the assert instead; set `RENEGADE_BREAK_ON_ASSERT=1` to stop even without a debugger.
- `--quit-after <seconds>` ends the game on its own; the `renegade_startup` test uses it with a placeholder data folder.
- `RENEGADE_AUDIO=off` turns sound output off.

## Notes for contributors

- Non-Windows builds compile with `-fshort-wchar`, so `wchar_t` is 16-bit as on
  Windows. Don't call the C library's `wcs*` functions directly; the names are
  mapped to the 16-bit versions in `Code/Platform/src/wwwchar.cpp`.
- `Code/Platform/scripts/fix_include_case.py` fixes `#include` spelling to match
  the files on disk.
- `Code/Platform/scripts/fix_for_scope.py` fixes the Visual C++ 6 `for`-loop
  scoping in a module from a GCC error log.
- The original Visual C++ 6 workspace (`Code/commando.dsw`) is unchanged.
