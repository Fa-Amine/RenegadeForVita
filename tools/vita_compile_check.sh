#!/bin/bash
# Compile every source file for the PS Vita's CPU without the full VitaSDK.
# Uses Ubuntu's arm-none-eabi GCC plus VitaSDK's public headers (cloned from
# GitHub), so it catches most Vita compile errors anywhere git works. It
# cannot link (that needs the real VitaSDK); a final "cannot find -lSce..."
# link error is expected. Usage: tools/vita_compile_check.sh [work folder]
set -e
REPO="$(cd "$(dirname "$0")/.." && pwd)"
W="${1:-$HOME/vita-check}"
mkdir -p "$W" && cd "$W"
command -v arm-none-eabi-g++ >/dev/null || \
    sudo apt-get install -y gcc-arm-none-eabi libnewlib-arm-none-eabi libstdc++-arm-none-eabi-newlib
clone() { [ -d "$2" ] || git clone -q --depth 1 "https://github.com/$1" "$2"; }
clone vitasdk/vita-headers vita-headers
clone vitasdk/pthread-embedded pthread-embedded
clone Rinnegatamante/vitaGL vitaGL
clone Rinnegatamante/vitaShaRK vitaShaRK
if [ ! -d newlib ]; then
    git clone -q --depth 1 --filter=blob:none --sparse https://github.com/vitasdk/newlib newlib
    (cd newlib && git sparse-checkout set newlib/libc/sys/vita)
fi
mkdir -p share
printf 'macro(vita_create_self)\nendmacro()\nmacro(vita_create_vpk)\nendmacro()\n' > share/vita.cmake
cat > toolchain.cmake <<TC
set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR arm)
set(CMAKE_C_COMPILER arm-none-eabi-gcc)
set(CMAKE_CXX_COMPILER arm-none-eabi-g++)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
set(F "-D__vita__ -D_POSIX_THREADS=1 -D_POSIX_BARRIERS=1 -D_POSIX_SPIN_LOCKS=1 -D_POSIX_READER_WRITER_LOCKS=1 -D_POSIX_TIMEOUTS=1 -D_UNIX98_THREAD_MUTEX_ATTRIBUTES=1 -mcpu=cortex-a9 -mfpu=neon -mfloat-abi=hard -mthumb")
set(F "\${F} -I$W/newlib/newlib/libc/sys/vita -I$W/newlib/newlib/libc/sys/vita/include -I$W/pthread-embedded -I$W/pthread-embedded/platform/vita -I$W/vita-headers/include -I$W/vitaGL/source -I$W/vitaShaRK/source")
set(CMAKE_C_FLAGS_INIT "\${F}")
set(CMAKE_CXX_FLAGS_INIT "\${F}")
set(VITA ON)
TC
VITASDK="$W" cmake -S "$REPO" -B "$W/build" -DCMAKE_TOOLCHAIN_FILE="$W/toolchain.cmake" >/dev/null
VITASDK="$W" cmake --build "$W/build" -j"$(nproc)" -- -k 2>&1 | grep -E "error:" | grep -v "cannot find -l\|collect2" || true
echo "Done. Errors other than the final link (if any) are listed above."
