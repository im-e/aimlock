# Aimlock: Roadmap v2 (requirements-first)

**Deadline: Monday 14 Dec 2026** (Tabula, WM9M2 Game and Engine Development). Written 30 Nov, so 15 days including today.

v1 was planned around making a polished aim trainer. Most of the marks (85/100) are for a fixed list of technologies, and the brief says game design isn't marked. v2 keeps the aim trainer and changes **where it happens**. Each scenario gets its own data-driven level, and between them the three levels cover every item on the checklist.

> **AI rules for this assignment:** only _AI Planning_ is allowed. This document is planning and research. It deliberately contains no C++ or HLSL to copy. Write every implementation yourself, keep your own notes on how you refined these ideas, and disclose AI planning use in the report. Don't include this file in the submission (it's also in the repo root, so delete it there or add it to `.gitignore` before you hand in).

---

## 1. Requirements matrix

Every row needs code, a screenshot and a report section. Tick them off here as they're done.

|Brief requirement|Where it appears|How|
|---|---|---|
|Textured, lit 3D levels|All three levels|Albedo textures, Blinn-Phong, directional light from the level file|
|Data-driven level loading (custom format)|All three levels + scenarios|`.lvl` and `.scn` text files, parsed at load. Nothing about a level is hard-coded|
|Opaque meshes|All levels|GEM props (crates, pillars, rocks) and box geometry|
|Alpha-tested meshes|Clearing (and Courtyard edges)|Grass cards and leaf cards, discarded in the PS below an alpha threshold|
|Vertex shader animation|Clearing, Gym|Wind sway on grass and trees, flags or banners waving|
|Instancing|Clearing, Gym backdrop|Trees and grass drawn with one instanced draw per mesh|
|FPS camera, keyboard + mouse|All levels|Mouse aims, WASD strafes inside a movement area the level defines|
|Animated characters + animation controller, interacting with the player|Courtyard|Skinned bot targets with an Idle / Strafe / Hit / Death state machine. They react to being shot|
|AABB/OBB collision detection + response|Gym, Courtyard|Targets bounce off solid boxes. Player movement slides along walls. Bot hitboxes. **Confirm with the lecturer what counts**|
|Normal mapping|All levels|Tangent-space normal maps on floors, walls and props|
|One effect from lectures|All levels|Skybox (required). Hit particles if time allows|

**Not on the list, so these are stretch only:** shadows, HDR/bloom, MSAA, PBR, a fancy UI. The custom UI only gets a minimal version (§6) because it's needed to make the game usable, and the lecturer suggested it may earn credit.

### Questions for the lecturer (ask this week)

1. Does AABB used for **target bouncing** and **player-vs-wall sliding** satisfy "collision detection and response"? Is ray-vs-AABB hitscan enough on its own? (Probably not, so plan for bouncing at least.)
2. Do **background animated characters** that react to the player (look at you, react to kills) count as "interacting"? Or should they be the targets? v2 assumes targets, with background characters as a bonus.
3. Is `stb_image` allowed, or should textures go through a class-provided loader / WIC?
4. Does the custom UI get marks, and roughly how much is it worth compared with the listed items?

---

## 2. Data-driven design: levels and scenarios

### The core idea: behaviour in code, everything else in data

You have three genuinely different behaviours (clicking, tracking, switching). Those stay as C++ classes, because behaviour is logic. **Everything else** (which room, how many targets, sizes, speeds, colours, spawn areas, duration, scoring) comes from files. That means:

- A new _variant_ (e.g. "B180 Small", "Controlsphere Fast") is a new file, with no recompile.
- The room and the rules are separate, so you could run the same rules in another room.
- The report gets a clear design argument (learning outcome 2: justifying design choices).

Two file types:

|File|Describes|Example|
|---|---|---|
|`levels/*.lvl`|The **place**: geometry, materials, props, instanced foliage, animated set-dressing, lights, sky, collision, player start, and named spawn **zones**|`gym.lvl`, `clearing.lvl`, `courtyard.lvl`|
|`scenarios/*.scn`|The **rules**: behaviour type, which level, duration, target settings, which zone to spawn in, scoring|`b180.scn`, `controlsphere.scn`, `voxts.scn`|

The scenario references zones **by name** ("spawn in zone `front_arc`"). The level defines where that zone is. That's the bit of separation that makes the whole thing hang together.

### Format choice

Use a simple line-based keyword format: one entry per line, `#` for comments, the first word is the keyword, and `key=value` pairs for optional settings. Reasons that are worth putting in the report:

- Readable and hand-editable, and diffs well in git.
- Trivial to parse with STL streams (no third-party JSON library, which keeps you clear of the "no internet code" rule).
- Errors can report `file:line`, which helps a lot while building levels.

The alternative worth mentioning in the report is a binary format, which is faster to load but can't be edited by hand. It's a good "what I'd do differently / at scale" point.

### Example level file (design sketch, adapt freely)

```
# levels/clearing.lvl  -- Controlsphere: open 360 degree clearing
name        Clearing
sky         textures/sky/day            # cubemap folder: px nx py ny pz nz
light       dir=-0.4,-1,0.3  colour=1,0.95,0.85  ambient=0.3

material    grassfloor  albedo=textures/ground_alb.png  normal=textures/ground_nrm.png  tiling=0.25
material    rock        albedo=textures/rock_alb.png    normal=textures/rock_nrm.png

mesh        pine        models/Pine.gem
mesh        grasscard   models/GrassCard.gem   alphatest=0.5   doublesided
mesh        rock        models/Rock.gem

box         ground      centre=0,-0.5,0  size=120,1,120  material=grassfloor  solid
object      rock        pos=6,0,-4  rot=0,40,0  scale=1.5  solid

instances   pine        scatter count=60 ring=35,55 seed=3        wind=0.15
instances   grasscard   scatter count=3000 area=-50,-50,50,50 seed=9  wind=0.4

player      pos=0,1.7,0  yaw=0  move=-2,-2,2,2      # WASD area (x/z min max)
zone        orbit       sphere centre=0,1.7,0  radius=14,22  height=0.5,6
```

### Example scenario file

```
# scenarios/b180.scn
name        B180
type        clicking               # selects the C++ behaviour class
level       levels/gym.lvl
duration    60
description Click the bouncing spheres

targets     count=4  radius=0.35  colour=1,0.3,0.3
spawn       zone=front_arc
motion      bounce  speed=6,10  gravity=9.8     # bounces off solid boxes (AABB)
score       kills
```

A **variant** is just another file, e.g. `b180_small.scn` with `radius=0.2`. The scenario select screen lists whatever is in `scenarios/`, so the variant appears with no code changes. Key best scores by the scenario file's name.

### How the code is shaped (described, not written)

- **Tokeniser/parser:** reads a file line by line, skips comments and blanks, splits each line into a keyword, positional values and a `key=value` map. Keep track of the line number for errors. One small helper set: get a float, a Vec3, a string, a flag, each with a default.
- **Level loader:** walks the entries and builds a `Level` object: meshes and materials (loaded once and shared through a name→resource cache), static objects, instance groups, animated props, collision boxes, zones, player settings, light and sky.
- **Scenario factory:** a map from type string (`clicking`, `tracking`, `switching`) to a function that creates that `Scenario` subclass. Each subclass gets a `configure` step that reads only the keys it understands from the parsed scenario. Warn on unknown keys, which catches typos.
- **Your existing `Scenario` base class carries over.** The change is that Controlsphere's `static constexpr` tuning becomes members filled from the file, with the current values as defaults. It also takes a `Level&` so it can query zones and colliders instead of assuming the player is at a fixed point.
- **Hot reload (F5):** re-parse the current level and scenario files and restart the run. Cheap to add once loading is a single function. It speeds up building the levels and is a nice report point.
- **Scatter is still data-driven:** `scatter count=60 seed=3` uses a seeded RNG, so the layout is identical every run, but you don't have to type 60 positions. The alternative is explicit `at=x,y,z` entries for hand-placed instances. Support both if there's time.

### Three different rooms

Each room is chosen to suit the scenario **and** to show off a different part of the checklist.

||**Gym** (B180, clicking)|**Clearing** (Controlsphere, tracking)|**Courtyard** (voxTargetSwitch, switching)|
|---|---|---|---|
|Feel|Indoor training hall, 180° in front of you|Open hilltop, 360° around you|Ruined courtyard / firing range|
|Why it suits the scenario|Walls and pillars give targets something to bounce off|Nothing blocks your view all the way round, the sky is the backdrop|Cover and distance between bots makes you switch|
|Showcases|Normal-mapped tile floor and walls, **AABB bounce response**, banner wind animation, instanced trees seen through an open side|**Alpha-tested grass**, **instanced trees**, **wind vertex animation**, skybox at its best|**Skinned animated bots + animation controller**, player WASD strafing with **AABB wall sliding**, crates as solid boxes|
|Background animation|Banners / flags (vertex shader)|Grass and trees swaying|Bots themselves. Optional spectator NPC that turns to watch you|

Use one level (e.g. the Clearing) as the **main menu backdrop** with a slowly orbiting camera. It looks good, and the marker sees the foliage straight away.

---

## 3. Feature notes (what to research and watch out for)

### 3.1 Engine foundation (needed by everything)

- **One shared shader-visible CBV/SRV/UAV heap** owned by `Core`, with a simple allocator. Only one can be bound at a time. Remove ImGui at the same time.
- **Root signature:** keep your root CBVs. Add a descriptor table for material textures (albedo, normal), a table for per-frame textures (sky cubemap), and static samplers (anisotropic wrap for textures, linear clamp, point clamp for UI). Leave room for a bone-matrix CBV and an instance buffer.
- Setting a root signature clears root arguments, so bind tables _after_ the PSO / root signature (you already have a comment about this in `main.cpp`).
- **Configurable PSO state:** cull mode, depth test/write/func, blend mode, input layout, RT format. You'll need variants for opaque, alpha-tested (cull none), skinned (different input layout), instanced (extra input slot), sky (depth LESS_EQUAL, no write), UI (alpha blend, no depth) and particles (additive).
- **Vertex format:** add UV and tangent (GEM's static vertex already has them). Skinned meshes need a second vertex format with bone IDs and weights (`GEMAnimatedVertex`).
- **Textures:** load as RGBA8, generate mips on the CPU (box filter), upload each mip with `GetCopyableFootprints` (256-byte row pitch). **Albedo = sRGB format, normal maps = linear (UNORM).** Getting that wrong subtly breaks lighting, and it's a good report point.

### 3.2 Normal mapping

- Build the TBN in the pixel shader. Re-orthogonalise T against N (Gram-Schmidt), B from the cross product times the tangent's `w` handedness. Transform the tangent by the world matrix like the normal.
- Procedural boxes from the level file need correct UVs (scaled by size × tiling so textures don't stretch) and tangents per face.
- Report: before/after screenshot with a debug toggle, and why tangent space (reusable maps, works on animated meshes).

### 3.3 Instancing (trees, grass)

- Two common approaches: a **second vertex buffer stepped per instance** (input classification PER_INSTANCE, carrying a world matrix as four float4 rows), or a **StructuredBuffer indexed by `SV_InstanceID`**. Use whichever your lectures used. The first fits the input-layout system you already have.
- One draw per instance group. Build the instance buffer once at load (it's static), so no per-frame upload.
- Report: draw-call count and frame time with instancing vs a loop of individual draws. Easy to measure, and good evidence for the evaluation section.

### 3.4 Alpha testing (grass, leaves)

- In the PS, sample the albedo alpha and discard below the threshold from the level file. Double-sided, so cull none.
- Watch out: with mipmaps, averaged alpha makes foliage thin out and vanish at distance. Known fixes are scaling alpha per mip level or alpha-to-coverage (needs MSAA). Even just describing the problem is a good limitations/report point.
- Alpha test vs alpha blending (no sorting needed, depth writes still work) is a strong theory paragraph.

### 3.5 Vertex shader animation (wind)

- Offset vertex positions in the VS with a sine of time + world position, weighted by height above the mesh base (or by UV.v on grass cards) so the roots stay still. Strength comes from the level file (`wind=`).
- Needs `time` in a per-frame constant buffer.
- Works together with instancing: each instance gets a different phase because the phase comes from world position.

### 3.6 Skinned animation + animation controller (bots)

- `GEMLoader` already loads bones and named animation sequences (`GEMAnimation`, `GEMAnimationSequence`, `GEMAnimatedVertex` with 4 bone IDs/weights). Check the lecture material for the class animation code you're allowed to build on.
- Per frame: find the two keyframes around the current time, interpolate (lerp position/scale, slerp rotation), build bone matrices down the hierarchy, multiply by the inverse bind (offset) matrices, upload them in a constant buffer, and skin in the VS using the 4 weights.
- **Animation controller** = a small state machine on top: `Idle → Strafe → Hit → Death`, with transition rules (shot → Hit → back to Strafe, health 0 → Death → respawn). Each state names a GEM sequence and whether it loops. Optional extra: crossfade between two poses over ~0.2 s when switching state.
- **Interaction with the player:** bots strafe in their lane, flinch when hit, play the death animation on kill and respawn. Optionally they turn to face the player. This matches the brief's "interact with the player in some way".
- **Hitboxes:** an AABB (or OBB rotated with the bot) per bot for the ray test, plus an optional head sphere. That's another collision use for the report.
- Put the bot model, lane positions and animation names in the scenario/level files, e.g. `bot model=robot idle=Idle strafe=Run hit=Hit death=Death`. Then the controller states are data-driven too.

### 3.7 Camera + movement

- Mouse look already works (raw input). Add WASD strafing relative to yaw (no flying), clamped to the level's `move=` area.
- Movement speed in the scenario file, so pure-aim scenarios can set it to 0 while the switching scenario allows it.

### 3.8 AABB collision (pending lecturer's answer)

- **Detection:** AABB vs AABB overlap test, sphere vs AABB (closest point on box), ray vs AABB (slab method) for hitscan against boxes and bot hitboxes.
- **Response:**
    - B180 targets: sphere vs solid boxes, reflect velocity on the contact axis, push out of penetration.
    - Player: move one axis at a time and undo that axis on overlap, which gives sliding along walls.
- The solid boxes come straight from the level file (`solid` flag), so collision is data-driven too.
- A debug toggle that draws collider wireframes (or translucent boxes) is very useful and makes a good screenshot.

### 3.9 Skybox

- A cubemap texture (6 faces, `TEXTURECUBE` SRV). Draw a cube around the camera with the view translation removed. Force depth to 1 in the VS, depth func LESS_EQUAL, no depth write, cull front faces. Each level names its sky folder.
- Fallback if assets are a problem: a procedural gradient sky in the PS.

### 3.10 Hit particles (optional second effect)

- CPU-simulated burst on kill, drawn as instanced camera-facing quads with additive blending, depth test on, depth write off. Reuses the instancing work. One upload buffer per frame in flight to avoid flicker.

---

## 4. Schedule

|Date|Work|Done means|
|---|---|---|
|**Mon 30 Nov**|Email lecturer (§1 questions). Shared heap, root tables + static samplers, configurable PSO state. Remove ImGui|Builds and runs as before with no ImGui|
|**Tue 1 Dec**|UV + tangent vertex format, texture loading with mips, sRGB vs linear formats|A textured cube with mipmaps|
|**Wed 2 Dec**|Normal mapping. File parser + **level loader v1** (materials, meshes, boxes, objects, light, player). F5 hot reload|Gym loads from `gym.lvl` with normal-mapped walls|
|**Thu 3 Dec**|**Scenario files + factory.** Move Controlsphere tuning into `controlsphere.scn`. Zones. Scenario select lists the folder|Controlsphere runs from files, a variant file appears in the list|
|**Fri 4 Dec**|B180 (clicking) + **AABB bounce** against solid boxes. Skybox|B180 playable in the Gym with a sky|
|**Sat 5 Dec**|**Instancing** (trees, grass), **alpha testing**, Clearing level|Clearing full of trees and grass at good FPS|
|**Sun 6 Dec**|**Wind vertex animation**. WASD movement + AABB wall sliding|Swaying foliage; you can strafe and can't walk through walls|
|**Mon 7 Dec**|Skinned mesh loading + bone-matrix VS skinning|One bot plays an animation|
|**Tue 8 Dec**|**Animation controller** + bot hitboxes + switching scenario + Courtyard level|voxTargetSwitch playable with animated bots|
|**Wed 9 Dec**|Minimal **UI**: solid quads + font atlas text. HUD (timer, score, accuracy, crosshair), results screen|No more stats in the title bar|
|**Thu 10 Dec**|UI menus with buttons, scenario select from file list. Hit particles if on track. **Feature freeze tonight**|Whole game playable with the mouse|
|**Fri 11 Dec**|Bugs. **FPS/ms measurements** along a set route through each level. Release build check|Data in a spreadsheet|
|**Sat 12 – Sun 13 Dec**|Finish report, screenshots, AI disclosure, final code comment pass|Report complete under 4000 words|
|**Mon 14 Dec**|Clean-machine test of the exe, zip solution + source + exe, **submit early in the day**|Submitted|

**Write report notes every day**: a few bullet points on theory, implementation and problems for whatever you built. The report then becomes editing rather than writing from scratch on the 12th.

### If you fall behind, cut in this order

1. Hit particles (the skybox already covers "one effect")
2. UI widgets: keep text HUD and results, use keyboard menus
3. Hot reload, scatter syntax (hand-place instances instead)
4. Animation crossfade (hard switches between states are fine)
5. Extra variant scenario files

**Never cut:** anything in the §1 matrix. A partly working implementation still earns marks if the report explains it, so stop and write up rather than leaving a feature out.

### Stretch (only after freeze-ready, in value order)

1. GPU timestamp queries per pass. Strengthens the evaluation section directly
2. Debug views (normals only, albedo only, collider boxes, wireframe)
3. Shadow mapping with PCF
4. HDR + tonemapping + bloom
5. MSAA (+ alpha-to-coverage for the grass)
6. Proper TTF text with kerning

---

## 5. Report plan (15 marks, 4000 words, +10% allowed)

|Section|Words|Content|
|---|---|---|
|Introduction|~300|The game, three scenarios, three levels, engine overview, frame diagram|
|Technologies (half theory, half implementation each)|~2700|Data-driven loading (~350), textures + normal mapping (~300), instancing (~250), alpha testing (~250), vertex shader animation (~250), skinned animation + controller (~400), camera/input (~200), collision (~300), skybox (~200), UI (~200)|
|Evaluation|~450|FPS and ms/frame along a fixed route through each level, as a graph. Explain spikes (looking into the grass field vs at a wall). Instanced vs non-instanced comparison|
|Limitations|~250|Known bugs, what didn't work (e.g. alpha-tested foliage thinning with mips)|
|Doing it differently|~200|e.g. data-driven from day one, plan around the brief's checklist earlier, binary level format, batching|
|Conclusion|~100|One paragraph|

- Code excerpts as **text**, not screenshots (screenshotted code is ignored).
- Screenshots of each feature, ideally before/after using debug toggles.
- AI disclosure: say AI was used for planning and idea development, and show how you changed the plan (this v1→v2 change is a good example).

## 6. Minimal UI (scoped down from v1)

Keep it as a small, self-contained system: screen-space quads positioned in pixels, a bitmap font atlas (monospace grid), and immediate-mode buttons using the hot/active pattern. Draw it last, straight to the backbuffer with alpha blending and no depth. Convert sRGB colour-picker values to linear before output, because the backbuffer is sRGB. Settings sliders and the debug panel are nice-to-haves, not requirements.

## 7. Submission checklist

- [ ] Every row of §1 has code, a screenshot and a report section
- [ ] Release exe runs from a clean folder (`resources/`, `levels/`, `scenarios/` next to it, and no dependency on VS's working directory)
- [ ] VS solution + all source (or GitHub link) with comments throughout
- [ ] No AI-generated code; this roadmap removed from the submission; AI planning disclosed
- [ ] Any third-party code (GEMLoader, stb if approved) credited in the README and report
- [ ] Report ≤ 4400 words, code in text format