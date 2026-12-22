# 3D Car Game

A simple 3D driving game written in C with [raylib](https://www.raylib.com/). Drive a built-in 3D car through a road-and-grass environment, avoid obstacles, and monitor your speed in the in-game HUD.

## Features

- Perspective 3D camera
- Forward, reverse, steering, braking, friction, and handbrake controls
- Collision detection for obstacles
- World boundary constraints
- Road markings, grass, a 3D car, an obstacle, and a tree
- Live speed and FPS display

## Controls

| Action | Keys |
| --- | --- |
| Accelerate | `W` or `Up Arrow` |
| Brake / reverse | `S` or `Down Arrow` |
| Steer left | `A` or `Left Arrow` |
| Steer right | `D` or `Right Arrow` |
| Handbrake | `Space` |
| Quit | Window close button or `Esc` |

## Requirements

- A C compiler, such as GCC or Clang
- raylib development libraries
- The development libraries required by raylib for your operating system

## Build and Run

Install raylib and its development dependencies, then build the project from the repository root.

### Linux

```sh
gcc main.c -o 3d-game -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
./3d-game
```

### macOS

```sh
clang main.c -o 3d-game -framework OpenGL -framework Cocoa -framework IOKit \
  -framework CoreVideo -framework CoreAudio -lraylib -lm
./3d-game
```

The exact Linux library flags can vary with your raylib installation. With raylib installed as a system package, linking `-lraylib -lm` may be sufficient.

## Project Files

- `main.c` - Game loop, physics, rendering, controls, and collision logic
- `main` - Prebuilt Mach-O executable for macOS ARM64

The `main` binary is platform-specific and should not be expected to run on Linux or Windows. Build `main.c` for your platform instead.
