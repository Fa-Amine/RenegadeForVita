# Building Renegade for Vita

This fork ports EA's released C&C Renegade source to the PS Vita, with a Linux
build used for debugging. No game data is in this repository. To play, you need
your own copy of the game, and the port reads its `Data` folder at run time.

## Linux (debug build)

The engine assumes 32-bit pointers, so the Linux build is 32-bit.

```sh
sudo apt install build-essential cmake gcc-multilib g++-multilib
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

## What builds today

| Module | State |
|---|---|
| `Code/Platform` | New Win32 compatibility layer: types, timers, threads, wide strings, files that ignore case, `FindFirstFile`, and a registry stored in `registry.ini` |
| `wwdebug`, `wwlib`, `WWMath`, `wwsaveload` | Compile and link on Linux; covered by `tests/core_smoke_test.cpp` |
| `wwbitpack`, `wwutil`, `wwtranslatedb`, `wwnet` | Compile on Linux (network code uses BSD sockets; Westwood Online left out) |
| `ww3d2`, `wwphys`, `WWAudio`, `wwui` | Compile on Linux as libraries. Not linkable into a program yet: the stand-in Direct3D 8 device and Miles sound functions are declared but not implemented |
| `Combat`, `Scripts`, `Commando` | Not ported yet |

## Notes for contributors

- Non-Windows builds compile with `-fshort-wchar`, so `wchar_t` is 16-bit as on
  Windows. Don't call the C library's `wcs*` functions directly; the names are
  mapped to the 16-bit versions in `Code/Platform/src/wwwchar.cpp`.
- `Code/Platform/scripts/fix_include_case.py` fixes `#include` spelling to match
  the files on disk.
- `Code/Platform/scripts/fix_for_scope.py` fixes the Visual C++ 6 `for`-loop
  scoping in a module from a GCC error log.
- The original Visual C++ 6 workspace (`Code/commando.dsw`) is unchanged.
