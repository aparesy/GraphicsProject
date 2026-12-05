# SkyCGP

A procedural 3D scene inspired by Skyrim: a randomly generated mountain landscape with castles, trees and rocks, a dragon flying overhead, and a full day/night cycle.

Final project for a computer graphics course, by Niels FORT and Alexandre PARESY. Built on the [CGP](https://imagecomputing.net/cgp/) library (C++17, OpenGL 3.3, GLSL).

![SkyCGP screenshot](assets/skycgp.png)

## Features

- **Procedural terrain**: multi-octave Perlin noise, a central mountain with ridged noise, and textures blended by altitude and distance to the mountain (rock, ground, snow).
- **Castles**: four castles with random polygonal layouts, towers, walls that follow the terrain, and snowy roofs.
- **Trees and rocks** placed at random, away from the castles, the lake and steep slopes.
- **Lake** with real-time reflection (the scene is rendered into a framebuffer from a mirrored camera).
- **Day/night cycle**: sun, two moons, day and night skyboxes that fade into each other, an animated aurora, and fog whose colour follows the time of day.
- **Clouds** and altitude fog.
- **Animated dragon**: it circles the mountain, flaps its wings with rigid rotations, and its wing membrane is deformed in a vertex shader.
- **First-person player camera** with gravity and jumping, or a creative mode with free flight.

## Build and run

Requirements: CMake 3.16 or later, a C++17 compiler, GLFW, and a GPU that supports OpenGL 3.3.

```bash
cmake -B build
cmake --build build -j
./build/project
```

On Windows, `scripts/visual-studio-generate.bat` generates a Visual Studio solution.

## Controls

| Key | Action |
|---|---|
| `W A S D` / `Z Q S D` / arrow keys | Move |
| Left click + drag | Rotate the camera |
| `Shift + C` | Capture the mouse (`Esc` to release it) |
| `Space` | Jump (normal mode) |
| `R` / `F` | Fly up / down (creative mode) |
| `Shift + F` | Toggle fullscreen |

The **GUI** panel switches between normal and creative mode, sets the time of day and the speed of the cycle, sets the fog density, and toggles the frame and wireframe display.

## Code layout

| File | Purpose |
|---|---|
| [src/scene.cpp](src/scene.cpp) | Scene setup, render loop, camera and GUI |
| [src/terrain.cpp](src/terrain.cpp) | Terrain generation and placement of castles, trees and rocks |
| [src/objects.cpp](src/objects.cpp) | Basic physics objects (groundwork for future entities) |
| [src/day_night_cycle.cpp](src/day_night_cycle.cpp) | Sun position and light intensity |
| [src/lakeframebuffer.cpp](src/lakeframebuffer.cpp) | Framebuffer for the lake reflection |
| [src/environment.cpp](src/environment.cpp) | Global environment: camera, light and shared uniforms |
| [shaders/](shaders/) | GLSL shaders (terrain, lake, roofs, clouds, aurora, sun, moon, dragon) |
| [assets/](assets/) | Textures, skyboxes and 3D models |

The technical choices are described in detail in the report (in French): [rapport.md](rapport.md) / [rapport.pdf](rapport.pdf).

## Credits

Some textures come from [Poly Haven](https://polyhaven.com/). The dragon is an existing model, split into parts in Blender so it could be animated.
