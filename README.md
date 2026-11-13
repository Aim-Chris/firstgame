# 3D Game (Raylib + C)

A simple first-person 3D game prototype built from scratch using [Raylib](https://www.raylib.com/) and C.

## Features
- First-person camera with mouse look and WASD movement
- Jumping with gravity
- Basic 3D scene with a grid
- Looping background music with pause/resume
- Fullscreen toggle
- FPS counter
- Built with pure C (no engine)

## Controls
| Key | Action |
|-----|--------|
| **W A S D** | Move |
| **Mouse** | Look around |
| **Space** | Jump |
| **F11** | Toggle fullscreen |
| **Tab** | Release / capture the mouse cursor |
| **M** | Pause / resume music |
| **ESC** | Close the game |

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

You can also double-click `game.exe` in Explorer. Run it from the project folder, since the music path is relative to the working directory.

If you add more `.c` files, list them after `main.c` in the `game.exe:` rule of the `Makefile`.

<details>
<summary>Compile without make</summary>

```bash
x86_64-w64-mingw32-gcc main.c -o game.exe \
    -I raylib-5.5_win64_mingw-w64/include \
    -L raylib-5.5_win64_mingw-w64/lib \
    -lraylib -lopengl32 -lgdi32 -lwinmm -static

./game.exe
```

</details>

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
gcc main.c -o game -lraylib -lm -lpthread -ldl -lrt -lX11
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

The game streams a music file of your choice. No audio is included in this repo.

1. Put your own audio file (`.mp3`, `.ogg`, `.wav`, or `.flac`) in `assets/music/`.
2. Set `MUSIC_PATH` near the top of `main.c` to that file's path.

## Project Structure

```
firstgame/
├── main.c
├── Makefile
├── .gitignore
├── assets/
│   └── music/
│       └── <your music file>
├── raylib-5.5_win64_mingw-w64/
└── game.exe
```

Build outputs (`game`, `game.exe`) and the downloaded Raylib folder are listed in `.gitignore`, so each person downloads Raylib themselves (step 2 above).