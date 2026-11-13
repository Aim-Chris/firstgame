# 3D Game (Raylib + C)

A simple 3D game prototype built from scratch using [Raylib](https://www.raylib.com/) and C.

## Features
- 3D camera with free movement (WASD + mouse)
- Basic 3D scene with grid and cube
- Built with pure C (no engine)

## Controls
- **WASD** — Move
- **Mouse** — Look around
- **ESC** — Close the game

## Requirements
- Linux (tested on WSL2 / Ubuntu on Windows 11)
- GCC
- Raylib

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