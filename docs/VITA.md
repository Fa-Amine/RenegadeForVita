# Building and running on the PS Vita

This builds `Renegade.vpk`, an installable Vita package. It is **untested on
hardware so far**: the first builds will surely need fixes, so please send back
the build errors or what happens on the console.

The game files are not in this repository and never will be. You copy your
own Renegade files to the Vita (step 4).

## 1. Install the VitaSDK (once, in WSL Ubuntu)

```
sudo apt install make git cmake python3 curl bzip2 xz-utils
echo 'export VITASDK=/usr/local/vitasdk' >> ~/.bashrc
echo 'export PATH=$VITASDK/bin:$PATH' >> ~/.bashrc
source ~/.bashrc
sudo mkdir -p $VITASDK && sudo chown $USER $VITASDK
git clone https://github.com/vitasdk/vdpm ~/vdpm
cd ~/vdpm && ./bootstrap-vitasdk.sh && ./install-all.sh
```

`install-all.sh` installs vitaGL and the other libraries the port links
(vitashark, mathneon). Check with `ls $VITASDK/arm-vita-eabi/lib | grep -i vitagl`.

## 2. Build

Use a build folder in your Linux home, not under `/mnt/c` (same reason as the PC build):

```
cmake -S <your clone of this repository> -B ~/rfv-vita \
      -DCMAKE_TOOLCHAIN_FILE=$VITASDK/share/vita.toolchain.cmake \
      -DCMAKE_BUILD_TYPE=Release
cmake --build ~/rfv-vita -j$(nproc)
```

The result is `~/rfv-vita/Renegade.vpk`. The PC tests are not built for the Vita.

### Quick check without the VitaSDK

`tools/vita_compile_check.sh` compiles every source file for the Vita's CPU
using Ubuntu's ARM compiler and VitaSDK's public headers. It can't make a
VPK, but it catches most Vita compile errors in a couple of minutes. The
final "cannot find -lSce..." link error is expected.

## 3. Prepare the Vita (once)

- **vitaGL needs the shader compiler module** `ur0:data/libshacccg.suprx`. Get
  it with ShaRKBR33D (it extracts it from your own system files), or follow
  any vitaGL game's install guide.
- Install VitaShell if you don't have it, for copying files.

## 4. Copy your game files

Copy your own Renegade install's files to `ux0:data/renegade/`, so that this
file exists:

```
ux0:data/renegade/data/always.dat
```

Keep the same folder layout as on PC (`data/`, and so on). Letter case
doesn't matter.

## 5. Install and run

Copy `Renegade.vpk` to the Vita (VitaShell's FTP or USB mode) and install it
from VitaShell. Then start "Renegade (Vita port)" from the home screen.

### Without building it yourself

Every push builds the VPK on GitHub. Open the repository's **Actions** tab,
pick the latest green "Build" run, and download the **Renegade-vpk** artifact
(a zip holding `Renegade.vpk`).

## 6. If something goes wrong

The game writes everything it prints to `ux0:data/renegade/renegade_log.txt`
(the file is replaced at each start). If it crashes, the Vita also saves a
crash dump in `ux0:data/` (a `.psp2dmp` file). Send both back.

## Controls

These are the same twin-stick controls as a PC controller (see `docs/BUILDING.md`):

| Vita | Game |
|---|---|
| Left stick | Move |
| Right stick | Look |
| R | Fire |
| L | Alternate fire |
| Cross | Jump |
| Circle | Crouch |
| Square | Reload |
| Triangle | Use / action |
| D-pad up / down | Change weapon |
| D-pad left | Zoom |
| D-pad right | Scores |
| Start | Menu |
| Select | Map |
| Front touch screen | Mouse for menus (touch to click) |

## What to expect, and what to send back

- **Build errors:** every file already compiles for the Vita's CPU with the
  check above, so the most likely problems are at link time (a missing or
  renamed Vita library). Paste the first error and I'll fix it.
- **Known gaps on the Vita** (vitaGL doesn't have these yet):
  - automatic texture coordinates, so chrome-like reflections and some projected shadows look flat
  - spot lights, which shine in all directions instead
- **On the console:** without game data the program exits immediately. A crash
  makes the Vita show an error code. A crash dump in `ux0:data/` (`.psp2dmp`)
  tells me where it happened.
- **Speed:** the PC build has had no optimisation for the Vita yet. Getting it
  running comes first; making it fast is a later stage.

## Switches for testing (port_options.ini)

The port's speed-ups can be turned off one at a time without a new build.
Create `ux0:data/renegade/port_options.ini` with any of these lines (1 = on,
0 = off) and restart the game:

    gpu_buffers=0
    keep_textures=1
    thin_particles=1

`gpu_buffers` draws static geometry from GPU memory (faster, but off by
default while a colour glitch is tracked down). `keep_textures` keeps
textures loaded while memory allows. `thin_particles` draws half the
particles of smoke and other busy effects. The log's first lines show the
build and the switches in use.
