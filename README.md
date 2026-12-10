# Aimlock

Aimlock is an FPS aim trainer in the spirit of KovaaK's, written in C++ on a custom DirectX 12 engine and renderer. It is being built as coursework for the WM9M2 Computer Graphics module.

## Status

Early development. The engine core (device, swap chain, command lists), shader and pipeline state management, constant buffers, textures, basic geometry and `.gem` static mesh loading are in place. Gameplay (targets, scenarios, scoring) is still to come.

## Requirements

- Windows 10 or 11
- Visual Studio 2026 with the **Desktop development with C++** workload (platform toolset v145)
- Windows SDK with Direct3D 12
- A DirectX 12 capable GPU

## Building and running

1. Open `aimlock.slnx` in Visual Studio.
2. Choose the `x64` platform and a `Debug` or `Release` configuration.
3. Build and run (F5).

Build output goes to `build/bin/<Platform>/<Configuration>/` and intermediates to `build/obj/`. Both are ignored by git.

## Project layout

```
include/
  Core/        Engine core (D3D12 device, command lists, timing)
  Graphics/    Shaders, PSOs, constant buffers, meshes, textures
  Geometry/    Primitive shapes and static meshes
  Maths/       Vectors, matrices, quaternions, colour
  Platform/    Win32 window and input
  Game/        The Game class: owns the window, renderer and scene, runs the frame loop
  External/    Third-party headers (stb_image, GEMLoader)
src/           Implementation files; main.cpp just creates and runs the Game
resources/
  models/      .gem models and their textures
  shaders/     HLSL vertex and pixel shaders
  skybox/      The sky panorama drawn around the arenas
  textures/    Surface textures
```

## Menu

The game opens on the main menu: **Play** lists every scenario found in `resources/levels`, **Settings** changes the settings below (saved straight to `settings.txt`), and **Quit** closes the game. In a scenario, Esc goes back to the menu.

## Settings

`settings.txt` in the project folder holds the player's settings, one `name value` per line:

- `cm360`: centimetres of mouse movement for a full 360 degree turn
- `dpi`: the mouse's DPI, so `cm360` comes out right
- `hfov`: horizontal field of view in degrees
- `vsync`: `on` or `off` (off by default, for the lowest input lag)
- `crosshair`: the crosshair image, any PNG in `resources/crosshairs`

Mouse look uses raw input, so Windows pointer speed and acceleration don't change the sensitivity. Press F5 in game to reload the sensitivity, FOV and vsync.

## Third-party code

- [stb_image](https://github.com/nothings/stb) by Sean Barrett (public domain / MIT)
- GEMLoader, the `.gem` model loader supplied with the module
