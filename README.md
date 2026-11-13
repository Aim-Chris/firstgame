# 3D Game (Raylib + C)

A simple first-person 3D game prototype built from scratch using [Raylib](https://www.raylib.com/) and C.

## Features
- First-person camera with mouse look and WASD movement
- Jumping with gravity
- Basic 3D scene with a grid and colored cubes
- Looping background music with pause/resume
- FPS counter
- Built with pure C (no engine)

## Controls
| Key | Action |
|-----|--------|
| **W A S D** | Move |
| **Mouse** | Look around |
| **Space** | Jump |
| **M** | Pause / resume music |
| **ESC** | Close the game |

## Requirements
- Linux (tested on WSL2 / Ubuntu on Windows 11)
- GCC
- Raylib 5.5 or newer (`IsMusicValid` is used; on older versions replace it with `IsMusicReady`)

## Install Raylib (Ubuntu / WSL)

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

## Build and Run

```bash
gcc main.c -o game -lraylib -lm -lpthread -ldl -lrt -lX11
./game
```

Run the executable from the folder that contains your music file, since the music path is relative to the working directory.

## Music

The game streams a music file of your choice. No audio is included in this repo.

1. Put your own audio file (`.mp3`, `.ogg`, `.wav`, or `.flac`) in the project folder.
2. Set `MUSIC_PATH` near the top of `main.c` to that file's name.

## Audio on WSL

WSL has no sound card, so ALSA needs to be routed to WSLg's PulseAudio server. If you see `Failed to initialize playback device` or ALSA `cannot find card '0'` errors:

```bash
sudo apt install -y libasound2-plugins pulseaudio-utils

cat > ~/.asoundrc << 'EOF'
pcm.default pulse
ctl.default pulse
EOF

pactl info
```

If `pactl info` fails to connect, set the server and add it to `~/.bashrc`:

```bash
export PULSE_SERVER=unix:/mnt/wslg/PulseServer
```

If `/mnt/wslg/PulseServer` doesn't exist, run `wsl --update` and then `wsl --shutdown` in Windows PowerShell and reopen WSL.

## Project Structure

```
firstgame/
├── main.c
└── <your music file>
```