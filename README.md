# Silent Road

A snowy, foggy first-person 3D game in the style of Silent Hill, built from scratch with [Raylib](https://www.raylib.com/) and C. You can walk around a foggy town, pick up a pistol, and play with friends on your local network.

## Features
- First-person camera with mouse look and Source-engine style movement (acceleration, friction, air strafing)
- Walking, running, crouching and jumping, with collision against buildings and cars
- Foggy, snowy world: a fog shader on every model and falling snow
- Road junction with buildings, a school, a gas station, parked cars and more (3D models loaded from `.glb` files)
- Pistol you can pick up from the sidewalk, with a first-person model and fire, reload and inspect animations
- Inventory slots (keys 1 to 5), a weapon HUD and a crosshair
- Main menu with a spinning view of the world and music
- Pause menu and an Options screen (FOV, mouse sensitivity, volume, fullscreen)
- LAN multiplayer for up to 4 players (host or join by IP address)
- Settings and the last IP address are saved between runs
- Built with pure C (no engine), split into small modules

## Controls
| Key | Action |
|-----|--------|
| **W A S D** | Move |
| **Mouse** | Look around |
| **Space** | Jump |
| **Left Shift** | Walk (slower) |
| **Left Ctrl** | Crouch |
| **E** | Pick up an item |
| **1 to 5** | Select an inventory slot (press again to put the item away) |
| **Left click** | Fire the pistol |
| **R** | Reload |
| **F** | Inspect the pistol |
| **M** | Pause / resume the music |
| **G** | Show / hide the collision boxes |
| **P** | Print your position to the console |
| **F11** | Toggle fullscreen |
| **ESC** | Open the pause menu (and go back in menus) |

## Menus

**Main menu**
- **Single Player** starts a game on your own.
- **Multiplayer** has **Host Game** and **Join Game**.
- **Options** opens the settings.
- **Close Game** quits.

**Pause menu** (press ESC in the game)
- **Back to Game**
- **Back to Main Menu**
- **Options**: the same screen as in the main menu
- **Close Game**

**Options**
- **FOV**: 50 to 110 degrees
- **Sensitivity**: mouse speed from 0.25x to 3.0x
- **Volume**: master volume, for the music and everything else
- **Display**: windowed or fullscreen

Settings are saved to `settings.txt` next to the game. Delete the file to go back to the defaults.

## Multiplayer (LAN)

Multiplayer uses UDP on port **7777**, with one player acting as the host and up to 4 players in total.

1. **Host:** pick Multiplayer, then Host Game, and tell your friends your local IP address (run `ipconfig` in Windows and look for the IPv4 address).
2. **Join:** pick Multiplayer, then Join Game, type the host's IP address and press Connect.
3. The last IP you connected to is remembered in `last_ip.txt`.

You see other players as simple capsules with a head and a line showing where they look.

If nobody can connect, allow `silent_road.exe` through the Windows firewall (private networks) so it can receive UDP traffic on port 7777.

## Requirements
- Windows 10/11 to run the game (built from WSL2 / Ubuntu with MinGW)
- Raylib 5.5 (`IsMusicValid` is used; on older versions replace it with `IsMusicReady`)

> **Why a Windows build?** The game uses `DisableCursor()` for mouse look. WSLg (Linux windows on WSL) doesn't support pointer lock, so the cursor stays visible and mouse look breaks. Running the game as a native Windows `.exe` fixes this. You can still edit and compile from WSL.

## Build for Windows

Cross-compile from WSL, then run the `.exe`.

**1. Install the MinGW cross-compiler and make**

```bash
sudo apt update
sudo apt install -y mingw-w64 make
```

**2. Download Raylib for Windows**

Download `raylib-5.5_win64_mingw-w64.zip` from the [Raylib releases page](https://github.com/raysan/raylib/releases) and unzip it into the project folder:

```bash
unzip raylib-5.5_win64_mingw-w64.zip
```

**3. Compile and run**

```bash
make        # compile silent_road.exe
make run    # compile (only what changed) and launch
make clean  # delete silent_road.exe and the build/ folder
```

The Makefile compiles each `.c` file on its own into the `build/` folder, so after the first build only the files you changed are recompiled. It finds every `.c` file in the project (up to two folders deep) by itself, so a new file needs no changes to the Makefile.

Run the game from the project folder, since the asset paths are relative to the working directory. You can also double-click `silent_road.exe` in Explorer from there.

## Adding new code

Each module lives in its own folder with a `.h` and a `.c` file. To add one:

1. Create the folder and files, for example `enemy/enemy.h` and `enemy/enemy.c`.
2. Include it with `#include <enemy/enemy.h>` (the project root is on the include path).
3. Run `make`. The Makefile picks up the new file by itself.

## Adding a building or other 3D model

Buildings live in `world/` and are loaded from `assets/buildings/`. Each one has the same three functions, for example `InitSchool`, `DrawSchool` and `UnloadSchool`, which are declared in `world/world.h` and called from `InitWorld`, `DrawWorld` and `UnloadWorld` in `world/world.c`.

To add a new one:

1. Put the `.glb` file in `assets/buildings/`.
2. Copy an existing building file, such as `world/corner_building.c`, and change the path and the names.
3. Tune the numbers at the top of the file: `SIZE` (how big), `YAW` (which way it faces, in steps of 90), the gaps to the road, and the position.
4. Add the three functions to `world/world.h` and call them in `world/world.c`.

The game prints the model's real height and footprint to the console when it loads, which helps with sizing.

## Music

- The game music is one track, set by `MUSIC_PATH` and `MUSIC_VOLUME` in `music/music.h`.
- The main menu song is set by `MENU_SONG` in `main_menu/menu.c`.
- Put your own `.mp3` files in `assets/music/`.

## Saved files

| File | What it holds |
|------|---------------|
| `settings.txt` | FOV, sensitivity, volume and fullscreen |
| `last_ip.txt` | The last IP address you joined |

Both are created next to the game when needed. They belong to each computer, so keep them out of git.

## Project Structure

```
firstgame/
├── main.c                 start-up: window, audio, settings, menu and game loop
├── Makefile
├── .gitignore
├── gameplay/              one game session (play, pause, back to the menu)
├── main_menu/             main menu and the Options screen
├── pause_menu/            the pause menu
├── settings/              FOV, sensitivity, volume, fullscreen (load, save, apply)
├── player/                movement, collision, mouse look, coordinates HUD
├── world/                 the world: road, buildings, cars, fog, snow, drawing a frame
├── items/                 pickups, inventory slots, weapon HUD, the pistol
├── viewmodel/             first-person pistol model and animations
├── crosshair/             the crosshair
├── net/                   LAN multiplayer (UDP) and drawing the other players
├── music/                 game music
├── window/                fullscreen toggle
├── assets/
│   ├── buildings/         .glb building models
│   ├── cars/              .glb car models
│   ├── road/              .glb road pieces
│   ├── items/             pistol models and animations
│   ├── textures/
│   └── music/             .mp3 files
├── build/                 object files (created by make)
├── raylib-5.5_win64_mingw-w64/
└── silent_road.exe
```

## .gitignore

Build outputs (`silent_road.exe`, `build/`), the downloaded Raylib folder and the per-computer files (`settings.txt`, `last_ip.txt`) are ignored, so each person downloads Raylib themselves (see above) and gets their own settings. Make sure these lines are in `.gitignore`:

```
build/
settings.txt
last_ip.txt
```
