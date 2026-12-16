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

- **Build errors** are likely in a few places that no compiler has seen yet:
  - networking (`wwnet` uses BSD sockets; the Vita's are close but not identical)
  - the GL calls vitaGL might not have (`glPolygonMode`, some texture-combine modes)
  - a missing system library at link time

  Paste the first error and I'll fix it.
- **On the console:** without game data the program exits immediately. A crash
  makes the Vita show an error code. A crash dump in `ux0:data/` (`.psp2dmp`)
  tells me where it happened.
- **Speed:** the PC build has had no optimisation for the Vita yet. Getting it
  running comes first; making it fast is a later stage.
