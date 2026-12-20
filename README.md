# Aimlock

Aimlock is an FPS aim trainer in the spirit of KovaaK's, written in C++ on a custom DirectX 12 engine and renderer.
It was made as coursework for the WM9M2 Computer Graphics module.

## Status

Complete and playable. The game opens on a main menu, offers three scenarios in three outdoor arenas, plays 60 second
rounds with a score and accuracy at the end, and uploads scores to an online top 10 for each scenario.

## Requirements

- Windows 10 or 11
- Visual Studio 2026 with the **Desktop development with C++** workload (platform toolset v145)
- Windows SDK with Direct3D 12
- A DirectX 12 capable GPU

## Building and running

1. Open `aimlock.slnx` in Visual Studio.
2. Choose the `x64` platform and a `Debug` or `Release` configuration (use Release to measure performance).
3. Build and run (F5).

Build output goes to `build/bin/<Platform>/<Configuration>/` and intermediates to `build/obj/`. Both are ignored by git.
The game reads `resources/`, `settings.txt` and `leaderboard.txt` from the project folder.

## Scenarios

Every `.aimlvl` file in `resources/levels` is loaded at start up and listed on the Play page.

| Scenario | Kind | What happens | Score |
| --- | --- | --- | --- |
| Bounce180 | Clicking | 6-7 spheres bounce in arcs off the floor across a 180 degree field. Click to destroy them. | Kills |
| Controlsphere | Tracking | One small sphere that can't be destroyed glides round in circles and jumps. Hold fire on it. | 100 per second on target |
| mimiTS | Target switching | 7-8 spheres drift slowly at different distances. Hold fire on one until it dies, then switch. | Kills |

A round is a 3 second countdown and then 60 seconds. At the end the results show the score and accuracy
(hits out of shots for clicking, time on target out of time held for tracking and switching).

## Controls

| Key | Does |
| --- | --- |
| Mouse / left button | Aim / shoot (or hold to track) |
| R | Restart the round |
| 1, 2, 3 | Switch arena |
| Esc | Back to the main menu |
| Enter | On the results screen, upload the score under the name typed |
| F1 | Show the corners of the spawn field (debug) |
| F2 | Show the FPS counter (average FPS and ms per frame over the last second) |
| F3 | Turn the shadow pass off and on (for measuring its cost) |
| F4 | Turn the grass off and on (for measuring its cost) |
| F5 | Reload `settings.txt` |

## Settings

The Settings page in the menu changes these and saves them straight to `settings.txt`, one `name value` per line:

- `cm360`: centimetres of mouse movement for a full 360 degree turn
- `dpi`: the mouse's DPI, so `cm360` comes out right
- `hfov`: horizontal field of view in degrees
- `vsync`: `on` or `off` (off by default, for the lowest input lag)
- `crosshair`: the crosshair image, any PNG in `resources/crosshairs`
- `shadowMapSize`: the shadow map's width and height in texels (2048 by default). Only read at start up.

Mouse look uses raw input, so Windows pointer speed and acceleration don't change the sensitivity.

## Online leaderboard

Each scenario has a board on dreamlo.com. `leaderboard.txt` holds one line per scenario: its name, the board's
private code (adds scores) and its public code (reads them). `Leaderboard` talks to the site with WinHTTP and
`ResultsBoard` shows the name box and the top 10 on the results screen.

## Project layout

```
include/
  Core/        Engine core (D3D12 device, swap chain, command lists, descriptor heaps, timing)
  Graphics/    Shaders, PSOs, constant and instance buffers, meshes, textures, lights, shadow map
  Geometry/    Cube, sphere, plane and .gem model loading
  Maths/       Vectors, matrices, quaternions, colour, collision (rays, spheres, AABB, OBB)
  Platform/    Win32 window, keyboard, raw mouse input
  Game/        Game loop, menu, HUD, levels, targets, grass, particles, skybox, crosshair, settings, leaderboard
  External/    Third-party headers (stb_image, GEMLoader)
src/           Implementation files; main.cpp just creates and runs the Game
resources/
  crosshairs/  Crosshair images (PNG)
  fonts/       Space Grotesk, used for all HUD and menu text
  levels/      The arenas, one .aimlvl file each
  models/      .gem models (acacia tree) and their textures
  shaders/     HLSL shaders, compiled at run time
  skybox/      The sky panorama drawn around the arenas
  textures/    Surface colour and normal maps, and the grass blades
report/        The LaTeX report and its figures
```

## Level files

A `.aimlvl` file is JSON, read with GEMLoader's `GEMScene`. Top level values set up the level (sun, fog, player
spawn, targets, spawn field, grass and shadow area); each list item is a `mesh` (a cube or a `.gem` model, with
optional texture, normal map and box collider) or an invisible `collider`. The full list of keys is at the top of
`include/Game/Level.h`.

## Where each graphics technique lives

- **Textured, lit level**: `GameObject` draws each mesh with `LitPS.hlsl`, `LitTexturedPS.hlsl` or
  `LitNormalMapPS.hlsl`. All three share the sun, shadow and fog code in `resources/shaders/Lighting.hlsli`.
- **Meshes**: `Cube.h` and `Sphere.h` build shapes in code; `Level::loadModel` loads `.gem` models (the trees).
- **Normal mapping**: `LitNormalMapPS.hlsl` builds a TBN matrix from the vertex normal and tangent (`Cube.h` has
  per-face tangents). `TextureManager::loadPair` puts the colour and normal map side by side (t0, t1).
- **Alpha-tested grass**: `GrassPS.hlsl` throws away the see-through pixels of `grass_blades.png` with `discard`.
- **Vertex shader animation**: `GrassVS.hlsl` bends the tops of the blades with sine waves over time (wind).
- **Instancing**: grass (`GrassField`), targets (`TargetManager`) and sparks (`ParticleSystem`) each go into an
  `InstanceBuffer` and are drawn with one `DrawIndexedInstanced` call.
- **Particles**: `ParticleSystem` bursts sparks out of a destroyed target. `ParticleVS.hlsl` turns each quad to face
  the camera and the PSO blends them additively with depth writes off.
- **Shadow mapping**: `ShadowMap` (`include/Graphics/ShadowMap.h`) draws the arena and targets from the sun into a
  depth texture each frame with an orthographic projection. `getSunlight` in `Lighting.hlsli` reads it with a
  comparison sampler and 3 x 3 PCF.
- **Fog and skybox**: `applyFog` in `Lighting.hlsli` fades surfaces into the fog colour; `Skybox` draws a panorama
  on a sphere around the camera and `SkyboxPS.hlsl` fades it into the same colour at the horizon.
- **Mipmaps**: `Texture::init` builds the mip chain on the CPU, weighting colours by alpha and keeping the alpha
  coverage of cut-out textures so distant grass doesn't thin out.
- **Collision**: `Maths/Collision.h`. Shots are rays tested against target spheres and wall AABBs; bouncing targets
  are spheres tested against the floor and walls.
- **HUD and menu**: `Hud` draws text from a font atlas made with GDI at start up, with an outline worked out in
  `HudTextPS.hlsl`, plus flat panels. Both are instanced.
- **FPS camera**: `FPSCamera` turns raw mouse counts into yaw and pitch using the `cm360` and `dpi` settings.

## Third-party code and assets

- [stb_image](https://github.com/nothings/stb) by Sean Barrett (public domain / MIT)
- GEMLoader, the `.gem` model loader supplied with the module
- [Space Grotesk](https://fonts.google.com/specimen/Space+Grotesk) font (SIL Open Font License, `resources/fonts/OFL.txt`)
- Surface textures from [ambientCG](https://ambientcg.com) (CC0)
- Skybox panorama from FreeStylized (freestylized.com, royalty free)
