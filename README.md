# 3D Game (Raylib + C)

A simple first-person 3D game prototype built from scratch using [Raylib](https://www.raylib.com/) and C.

## Features
- First-person camera with mouse look and WASD movement
- Jumping with gravity
- Flat 3D scene with a road floor and yellow road lines
- Background music playlist loaded from `assets/music/`
- Fullscreen toggle
- FPS counter
- Code split into small modules (player, world, music, window)
- Built with pure C (no engine)

## Controls
| Key | Action |
|-----|--------|
| **W A S D** | Move |
| **Mouse** | Look around |
| **Space** | Jump |
| **F11** | Toggle fullscreen |
| **M** | Pause / resume music |
| **N** | Skip to the next track |
| **ESC** | Close the game |
| **CTRL**| Crounch |
| **G** | Toggle Collison boxes |

## Requirements
- Windows 10/11 to run the game (built from WSL2 / Ubuntu with MinGW)
- Raylib 5.5 or newer (`IsMusicValid` is used; on older versions replace it with `IsMusicReady`)

> **Why a Windows build?** The game uses `DisableCursor()` for mouse look. WSLg (Linux windows on WSL) doesn't support pointer lock, so the cursor stays visible and mouse look breaks. Running the game as a native Windows `.exe` fixes this. You can still edit and compile from WSL.

## Build for Windows (recommended)

Cross-compile from WSL, then run the `.exe`.

**1. Install the MinGW cross-compiler and make**

```bash
sudo apt update
sudo apt install -y mingw-w64 make
```

**2. Download Raylib for Windows**

Download `raylib-5.5_win64_mingw-w64.zip` from the [Raylib releases page](https://github.com/raysan5/raylib/releases) and unzip it into the project folder:

```bash
unzip raylib-5.5_win64_mingw-w64.zip
```

**3. Compile and run**

```bash
make        # compile game.exe
make run    # compile (if needed) and launch
make clean  # delete game.exe
```

You can also double-click `game.exe` in Explorer. Run it from the project folder, since the music folder path is relative to the working directory.

<details>
<summary>Compile without make</summary>

```bash
x86_64-w64-mingw32-gcc main.c player/player.c world/world.c music/music.c window/window.c \
    -o game.exe -I. \
    -I raylib-5.5_win64_mingw-w64/include \
    -L raylib-5.5_win64_mingw-w64/lib \
    -lraylib -lopengl32 -lgdi32 -lwinmm -static

./game.exe
```

</details>

## Adding new code

Each module lives in its own folder with a `.h` and a `.c` file. To add one:

1. Create the folder and files, for example `enemy/enemy.h` and `enemy/enemy.c`.
2. Include it with `#include "enemy/enemy.h"` (quotes, not angle brackets).
3. Add the paths to `SRCS` and `HDRS` in the `Makefile`.

## Build for Linux (optional)

Mouse capture doesn't work under WSLg, so this build is only useful on a native Linux desktop.

```bash
sudo apt update
sudo apt install -y build-essential git cmake
sudo apt install -y libasound2-dev libx11-dev libxrandr-dev libxi-dev libgl1-mesa-dev libglu1-mesa-dev libxcursor-dev libxinerama-dev libwayland-dev libxkbcommon-dev

cd ~
git clone https://github.com/raysan5/raylib.git
cd raylib/src
make PLATFORM=PLATFORM_DESKTOP
sudo make install
sudo ldconfig
```

Then, from the project folder:

```bash
gcc main.c player/player.c world/world.c music/music.c window/window.c \
    -I. -o game -lraylib -lm -lpthread -ldl -lrt -lX11
./game
```

### Audio on WSL (Linux build only)

WSL has no sound card, so ALSA needs to be routed to WSLg's PulseAudio server. If you see `Failed to initialize playback device` or ALSA `cannot find card '0'` errors:

```bash
sudo apt install -y libasound2-plugins pulseaudio-utils

cat > ~/.asoundrc << 'EOF'
pcm.default pulse
ctl.default pulse
EOF

pactl info
```

## Music

The game plays every `.mp3` file in `assets/music/` as a playlist, in filename order. When a track ends, the next one starts. No audio is included in this repo.

1. Put your own `.mp3` files in `assets/music/`.
2. To change the folder or volume, edit `MUSIC_DIR` and `MUSIC_VOLUME` in `music/music.h`.

Prefix filenames with `01_`, `02_` and so on to control the order.

## Project Structure

```
firstgame/
├── main.c
├── Makefile
├── .gitignore
├── player/
│   ├── player.h
│   └── player.c
├── world/
│   ├── world.h
│   └── world.c
├── music/
│   ├── music.h
│   └── music.c
├── window/
│   ├── window.h
│   └── window.c
├── assets/
│   └── music/
│       └── <your mp3 files>
├── raylib-5.5_win64_mingw-w64/
└── game.exe
```

Build outputs (`game`, `game.exe`), the music files and the downloaded Raylib folder are listed in `.gitignore`, so each person downloads Raylib and adds their own music (see above).