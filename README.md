# Aimlock

An FPS aim trainer in the style of KovaaK's, built in C++ on my own DirectX 12 engine and renderer for the WM9M2 Computer Graphics module.

Aimlock has three timed scenarios, one for each core aiming skill, and each one is played in its own 3D level. Levels and scenarios are **data-driven**: they're loaded from custom text files, so new rooms and scenario variants can be added without recompiling.

All of the UI (menus, HUD, crosshair, results) is drawn by a custom UI renderer built from screen-space quads and a font atlas. No UI libraries.

## Scenarios and levels

| Scenario | Skill | Level | How it plays |
|---|---|---|---|
| **B180** | Clicking | **Gym**: indoor training hall | Small spheres bounce in arcs across a 180° arena, rebounding off walls and pillars. One click kills each one, and it respawns somewhere else. |
| **Controlsphere** | Tracking | **Clearing**: open hilltop surrounded by trees and grass | A single sphere drifts all around you at varying speed and distance, with gentle jumps. Hold fire and keep your crosshair on it. |
| **voxTargetSwitch** | Target switching | **Courtyard**: ruined courtyard with cover | Animated bots strafe across a wide arc. Track one until it dies, then switch to the next. |

### Scoring

- **B180:** kills, with accuracy (hits / shots) shown alongside
- **Controlsphere:** time on target × 100 (6000 is perfect). Accuracy = time on target / time firing
- **voxTargetSwitch:** kills, with tracking accuracy shown alongside

Every run is saved to `scores.txt` with its score, accuracy, your cm/360 at the time and the date. Each scenario has a top 10 leaderboard built from that history.

## Data-driven levels and scenarios

Behaviour lives in code and everything else lives in data. There are three scenario behaviours in C++ (`clicking`, `tracking`, `switching`). Each scenario file picks one of them and sets its rules, and each level file describes a room.

| Folder | File type | Describes |
|---|---|---|
| `levels/` | `.lvl` | The place: materials, meshes, boxes and props, instanced foliage, animated set dressing, light, skybox, collision boxes, player start and movement area, named spawn zones |
| `scenarios/` | `.scn` | The rules: behaviour type, which level, duration, target settings, which zone to spawn in, scoring |

The format is line-based: one entry per line, `#` starts a comment, the first word is the keyword, and optional settings are `key=value` pairs. Parse errors report the file and line number.

```
# scenarios/b180.scn
name        B180
type        clicking
level       levels/gym.lvl
duration    60
targets     count=4  radius=0.35  colour=1,0.3,0.3
spawn       zone=front_arc
motion      bounce  speed=6,10  gravity=9.8
score       kills
```

The scenario select screen lists every file in `scenarios/`, so a variant (e.g. `b180_small.scn` with a smaller radius) is just a new file. Press **F5** in game to reload the current level and scenario files.

## Current state

The game runs through a state machine: **Main menu → Scenario select → Countdown → Playing → Results**, plus **Settings**, **Leaderboard** and **Paused** (Esc, or if the window loses focus). **Controlsphere** is fully playable and its scores are saved. Until the UI renderer is in, the window title shows the current screen and stats, and the full leaderboard is printed to Visual Studio's Output window.

## Features

### Graphics and engine
- [x] DirectX 12 renderer: swapchain, command lists, fences, root signature, PSO manager
- [x] Shader reflection with automatic constant buffers (ring-buffered per draw)
- [x] Blinn-Phong lighting with a directional light
- [x] Gamma-correct sRGB output
- [x] .gem model loading and procedural sphere meshes
- [ ] Shared descriptor heap, descriptor tables and static samplers
- [ ] Textures with mipmaps and anisotropic filtering
- [ ] Normal mapping
- [ ] Data-driven level loading from `.lvl` files, with hot reload
- [ ] Instanced meshes (trees, grass)
- [ ] Alpha-tested meshes (grass and leaf cards)
- [ ] Vertex shader animation (wind on foliage, waving banners)
- [ ] Skinned animated characters with an animation controller (Idle / Strafe / Hit / Death)
- [ ] AABB collision detection and response (bouncing targets, player sliding along walls, bot hitboxes)
- [ ] Skybox
- [ ] Instanced, additively blended hit particles
- [ ] Stretch: GPU timings per pass, debug views, shadow mapping, HDR + bloom, MSAA

### Gameplay
- [x] Game state machine: main menu, scenario select, settings, leaderboard, 3-2-1 countdown, 60 s run, pause, results
- [x] `Scenario` base class, so each scenario only handles its own targets and scoring
- [x] Controlsphere
- [ ] Scenarios loaded from `.scn` files through a scenario factory
- [ ] B180
- [ ] voxTargetSwitch
- [ ] WASD movement inside an area set by the level
- [x] Hitscan shooting with every click counted (no clicks lost between frames)
- [x] Raw mouse input (no acceleration)
- [x] Sensitivity matching: pick your game's yaw (CS2/Apex, Valorant, Overwatch 2), enter your sens and DPI, and see your cm/360
- [x] Field of view in horizontal degrees
- [x] Settings saved to `settings.txt`
- [x] Every run saved to `scores.txt`, with a top 10 leaderboard per scenario
- [x] Cursor freed in menus and locked while aiming
- [x] Target lights up while you're tracking it

### UI (custom renderer)
- [ ] Screen-space quads positioned in pixels
- [ ] Bitmap font atlas text renderer
- [ ] Immediate-mode buttons (and sliders if time allows)
- [ ] HUD: timer, score, live accuracy, crosshair
- [ ] Menus, pause and results screens

## Controls

| Input | Action |
|---|---|
| Mouse | Aim |
| Left click | Shoot (hold to track in Controlsphere and voxTargetSwitch) |
| W A S D | Move (in scenarios that allow movement) |
| Enter / Space | Main menu: play. Scenario select: start. Results: retry |
| Up / Down | Pick a scenario or a setting |
| Left / Right | Change a setting (hold Shift for bigger steps), switch leaderboard |
| S | Settings (from the main menu or the pause menu) |
| L | Leaderboard (from scenario select or results) |
| Esc | Back. Pauses or resumes during a run, quits from the main menu |
| Q | Quit the run while paused (not saved) |
| F5 | Reload the current level and scenario files |

The keyboard menu shortcuts get replaced by proper buttons once the UI renderer is done.

## Building

Requirements:
- Windows 10/11 with a DirectX 12 capable GPU
- Visual Studio 2022 or later with the **Desktop development with C++** workload (the Windows SDK provides `d3d12`, `dxgi` and `d3dcompiler`)

Steps:
1. Open `aimlock.slnx`.
2. Select **x64** and **Debug** or **Release**.
3. Build and run. The working directory needs to be the project root so the `resources/`, `levels/` and `scenarios/` paths resolve.

Shaders are compiled at startup and cached next to the source as `.cso` files. `settings.txt` and `scores.txt` are created in the project root the first time you change a setting or finish a run, and are git-ignored.

## Project structure

```
include/Engine/           engine headers: Graphics, Maths, Platform, External
src/Engine/               engine implementation
include/Game/             game headers: Game (state machine), GameState, Scenario, Settings, ScoreBoard, Camera, GameObject
include/Game/Scenarios/   one header per scenario behaviour
src/Game/                 game implementation (src/Game/Scenarios/ for the scenarios)
src/main.cpp              entry point, main loop and scene drawing
levels/                   level files (.lvl)
scenarios/                scenario files (.scn)
resources/                models (.gem), textures, shaders
```

## Third-party code

- GEMLoader: .gem model loader supplied with the module
- stb_image v2.34 (Sean Barrett, public domain / MIT): PNG/JPG/TGA/BMP loading, `include/Engine/External/stb_image.h`. Use approved by the module lecturer
