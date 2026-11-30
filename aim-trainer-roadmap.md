# Aimlock: Day-by-Day Plan

**Deadline: Monday 14 Dec 2026** (Tabula, WM9M2 Game and Engine Development). 15 days including today (Mon 30 Nov).

Three scenarios, each in its own data-driven level, so that between them they cover every technology the brief marks:

|Level|Scenario|Shows off|
|---|---|---|
|**Gym** (indoor hall)|B180 (clicking)|Normal mapping, AABB bounce, waving banners|
|**Clearing** (open hilltop)|Controlsphere (tracking)|Alpha-tested grass, instanced trees, wind animation, skybox|
|**Courtyard**|voxTargetSwitch (switching)|Animated bots + animation controller, WASD + wall sliding|

> **AI rule:** only _AI Planning_ is allowed. This plan contains no code to copy, so write all implementations yourself and disclose AI planning in the report. Keep this file out of the submission.

Every day ends with **Report notes**: 3–5 bullets on theory, what you implemented and what went wrong. It takes 10 minutes, and it turns the report into editing instead of writing from scratch.

---

## Week 1: engine, data and the first two scenarios

### Day 1 · Mon 30 Nov: Descriptor heap, root signature, PSO state

**Goal:** the engine can bind textures and multiple PSO variants. Nothing visible changes yet.

- [x] Email the lecturer the 4 questions at the bottom of this plan
- [x] Move the shader-visible CBV/SRV/UAV heap into `Core` (≈1024 slots) with a simple allocator that hands out contiguous blocks
- [x] Remove ImGui (`DebugUI`, ImGui sources, the WndProc handler call). Hard-code any values you were tuning
- [x] Call `SetDescriptorHeaps` once at the start of each frame
- [x] Root signature: keep root CBVs b0 (VS) and b1 (PS); add a **material table** (t0 albedo, t1 normal), a **per-frame table** (t2 sky cubemap), and leave room for a bone-matrix CBV (b2) and an instance buffer
- [x] Static samplers: s0 anisotropic wrap, s1 linear clamp, s2 point clamp (UI)
- [x] `PSOManager`: create from a state struct (cull, depth test/write/func, blend Opaque/Alpha/Additive, input layout, RT format)
- [x] Update the root layout comments in `Shader.h`

**Watch out:** binding a root signature clears all root arguments, so bind tables _after_ the PSO. When a draw silently does nothing, check that the PSO's RT/DSV formats match what's bound.  
**Done when:** the game runs exactly as before, with no ImGui and no debug-layer errors.

---

### Day 2 · Tue 1 Dec: Vertex format and textures

**Goal:** a textured cube with mipmaps.

- [x] `Vertex` gains `tangent` (Vec4) and `u, v`. Drop the per-vertex colour. Update `inputLayout()` (TANGENT, TEXCOORD)
- [x] Fill UVs/tangents in `loadGEM` (from `GEMStaticVertex`) and in the sphere generator
- [x] Texture loader (confirm stb_image is allowed, or use WIC): always load as RGBA8
- [x] CPU mip generation: 2×2 box filter, halve until 1×1
- [x] Upload all mips: `GetCopyableFootprints`, copy row by row into the 256-byte-pitched upload buffer, one `CopyTextureRegion` per mip
- [x] Format per use: **albedo = `R8G8B8A8_UNORM_SRGB`, normal maps = `R8G8B8A8_UNORM`**
- [x] SRV into the shared heap. `Material` struct = a block of slots + texture pointers
- [x] Shader: sample albedo with s0, multiply into the existing Blinn-Phong

**Watch out:** loading a normal map as sRGB makes the lighting subtly wrong (good report point). Avoid the huge T-Rex PNGs for now.  
**Done when:** a textured cube renders, and a tiled floor doesn't shimmer at a distance.

---

### Day 3 · Wed 2 Dec: Normal mapping and the level loader

**Goal:** the Gym loads from `levels/gym.lvl` with normal-mapped walls.

- [ ] Normal mapping in the PS: tangent to world in the VS, Gram-Schmidt in the PS, bitangent = cross × tangent.w, sample and remap the normal map to [-1, 1]
- [ ] Debug key to toggle normal mapping (needed for before/after screenshots)
- [ ] **File parser:** read line by line, skip `#` comments and blanks, first word = keyword, then positional values and `key=value` pairs. Track line numbers for errors (`gym.lvl:14: unknown keyword`)
- [ ] Helpers: get float / Vec3 / string / flag with a default
- [ ] **Level loader v1** keywords: `name`, `light`, `material`, `mesh`, `box` (procedural, UVs scaled by size × tiling, tangent per face), `object`, `player`, `zone`
- [ ] Resource cache: name → mesh/material, so repeated entries share one GPU resource
- [ ] Write `gym.lvl`: floor, walls, pillars, a few crates
- [ ] **F5 hot reload:** re-parse and rebuild the level

**Level file sketch:**

```
name      Gym
light     dir=-0.3,-1,0.2  colour=1,0.95,0.9  ambient=0.25
material  tiles  albedo=textures/tiles_alb.png  normal=textures/tiles_nrm.png  tiling=0.5
box       floor  centre=0,-0.5,0  size=40,1,40  material=tiles  solid
object    crate  pos=4,0,10  rot=0,30,0  solid
player    pos=0,1.7,0  yaw=0  move=0,0,0,0
zone      front_arc  box  centre=0,4,20  size=30,8,6
```

**Done when:** editing `gym.lvl` and pressing F5 changes the room.

---

### Day 4 · Thu 3 Dec: Scenario files and factory

**Goal:** Controlsphere runs entirely from files, and a variant appears without recompiling.

- [ ] Scenario file keywords: `name`, `type`, `level`, `duration`, `description`, `targets`, `spawn`, `motion`, `score`
- [ ] **Factory:** map from type string (`clicking` / `tracking` / `switching`) to a create function
- [ ] Add a `configure(parsed file)` step to `Scenario`. Unknown keys produce a warning (catches typos)
- [ ] Controlsphere: turn the `static constexpr` tuning into members read from the file, with the current values as defaults
- [ ] Scenarios get a `Level&` so they can ask for zones and colliders instead of assuming a fixed player position
- [ ] Scenario select lists every file in `scenarios/` (`std::filesystem::directory_iterator`)
- [ ] Best scores keyed by the scenario file's name
- [ ] Write `controlsphere.scn` and `controlsphere_fast.scn`

**Done when:** you can add `controlsphere_fast.scn` and play it without recompiling.

---

### Day 5 · Fri 4 Dec: B180, AABB bounce, skybox

**Goal:** B180 is playable in the Gym, under a sky.

- [ ] `ClickingScenario` (B180): N spheres that jump and fall in arcs, one click kills, respawn in the zone
- [ ] **Collision maths:** AABB vs AABB, sphere vs AABB (closest point on the box), ray vs AABB (slab method)
- [ ] **Bounce response:** sphere vs every `solid` box, push out along the contact normal, reflect velocity on that axis (with a bit of energy loss)
- [ ] Collider debug view (F2): draw solid boxes as wireframe or translucent
- [ ] **Skybox:** load 6 faces into a cubemap (`DepthOrArraySize = 6`, `TEXTURECUBE` SRV), draw a cube with the view translation removed, depth forced to 1 in the VS, LESS_EQUAL depth test, no depth write, front-face culling
- [ ] `sky` keyword in the level file
- [ ] Write `b180.scn`

**Done when:** spheres bounce off pillars, you can shoot them, scores save, and the sky shows.

---

### Day 6 · Sat 5 Dec: Instancing and alpha testing

**Goal:** the Clearing, full of trees and grass, at a good FPS.

- [ ] **Instancing:** a second vertex buffer stepped per instance (`PER_INSTANCE_DATA`, world matrix as 4 × float4), or a StructuredBuffer indexed by `SV_InstanceID`. Use whichever your lectures used
- [ ] Instanced PSO + VS variant. Instance buffer built once at load (it's static)
- [ ] `instances` keyword: `at=x,y,z` (hand-placed) and `scatter count= area= / ring= seed=` (seeded RNG, so the same layout every time)
- [ ] **Alpha test:** sample albedo alpha in the PS and `clip()` below the threshold; cull none (double-sided cards)
- [ ] `alphatest=` and `doublesided` flags on `mesh`
- [ ] Find or make tree and grass card models + textures with alpha
- [ ] Write `clearing.lvl`. Point `controlsphere.scn` at it
- [ ] Measure frame time / draw calls: instanced vs a loop of single draws (for the evaluation section)

**Watch out:** mipmapped alpha makes foliage thin out and disappear at distance. Note it for the limitations section, or fix it by scaling alpha per mip.  
**Done when:** Controlsphere runs in a grass field ringed by trees.

---

### Day 7 · Sun 6 Dec: Wind animation and WASD movement

**Goal:** swaying foliage, and the player can strafe but not walk through walls.

- [ ] Per-frame CB gets `time`
- [ ] **Wind in the VS:** offset position by a sine of (time + world position), weighted by height above the base (or UV.v on grass cards) so roots stay still. Strength from `wind=` in the level file
- [ ] Banners/flags in the Gym using the same idea (`animated` keyword)
- [ ] **WASD movement:** strafe relative to yaw, no flying, speed from the scenario file (0 = static)
- [ ] **Player collision response:** player as an AABB. Move one axis at a time and undo that axis on overlap, which slides you along walls
- [ ] Clamp to the level's `move=` area

**Done when:** the Clearing visibly sways, and you can move in the Gym without passing through crates.

---

## Week 2: animated characters, UI and submission

### Day 8 · Mon 7 Dec: Skinned meshes

**Goal:** one bot plays an animation.

- [ ] Check the lecture materials for the class animation code you're allowed to build on
- [ ] Skinned vertex format from `GEMAnimatedVertex` (position, normal, tangent, UV, 4 bone IDs, 4 weights) + input layout + PSO
- [ ] Load bones and sequences with `GEMModelLoader::load(file, meshes, animation)`
- [ ] Sampling: find the two frames around time t, lerp position/scale, slerp rotation
- [ ] Build bone matrices down the hierarchy, multiply by each bone's offset (inverse bind) matrix
- [ ] Upload bone matrices to the b2 CBV. VS blends 4 bone transforms by weight
- [ ] Find a humanoid/robot GEM model with Idle / Run / Hit / Death-style sequences (print the sequence names on load)

**Watch out:** if the mesh explodes, check matrix order (row- vs column-major) and the multiplication order of parent × local × offset.  
**Done when:** a bot stands in the Courtyard looping its idle animation.

---

### Day 9 · Tue 8 Dec: Animation controller and the switching scenario

**Goal:** voxTargetSwitch is playable with animated bots.

- [ ] **Animation controller:** a state machine with `Idle`, `Strafe`, `Hit`, `Death`. Each state = sequence name + loop flag + speed. Transitions: shot → Hit → back to Strafe; health 0 → Death → respawn after a delay
- [ ] Optional: crossfade between poses over ~0.2 s on state change
- [ ] State names come from the file: `bot model=robot idle=Idle strafe=Run hit=Hit death=Death`
- [ ] `SwitchingScenario`: bots strafe in lanes, have health, die from sustained tracking, then the next one is up
- [ ] **Bot hitboxes:** ray vs AABB per bot (+ optional head sphere)
- [ ] Bots turn to face the player (simple yaw)
- [ ] Write `courtyard.lvl` (low walls, crates, WASD area) and `voxts.scn`

**Done when:** you can play all three scenarios start to finish.

---

### Day 10 · Wed 9 Dec: UI part 1 (HUD and results)

**Goal:** stats are drawn on screen, not in the title bar.

- [ ] UI PSO: alpha blend, no depth, cull none, no input layout, drawn last straight onto the backbuffer
- [ ] Screen-space quad: rect in pixels → NDC in the VS from `SV_VertexID`, 4 vertices as a triangle strip
- [ ] Modes: solid colour / font (atlas red channel = coverage) / image
- [ ] Convert sRGB colour values to linear on the CPU before output (the backbuffer is sRGB)
- [ ] Monospace bitmap font atlas (16×16 ASCII grid, `R8_UNORM`, no mips) + `text()` and `measure()`. Snap to whole pixels
- [ ] Layout in 1920×1080 reference space, scaled by screen height
- [ ] HUD: timer, score, accuracy, crosshair (4 rects + dot)
- [ ] Countdown 3-2-1 and results screen

**Done when:** a full run shows the HUD and a results screen without the title bar.

---

### Day 11 · Thu 10 Dec: UI part 2 (menus), particles. **Feature freeze tonight**

**Goal:** the whole game is playable with the mouse.

- [ ] Immediate-mode button: hot (hovered), active (pressed on it), clicked (released while hot and active). Three shades
- [ ] Main menu (Play / Settings / Quit), scenario select (from the file list, with best score), pause, results (Retry / Menu)
- [ ] Main menu backdrop: the Clearing, with a slowly orbiting camera
- [ ] If time: sensitivity and FOV sliders
- [ ] If time: **hit particles**: CPU burst on kill, instanced camera-facing quads, additive blend, depth write off, one upload buffer per frame in flight
- [ ] **Freeze:** after tonight, no new features

**Done when:** you can launch the exe, pick any scenario, play and see results using only the mouse.

---

### Day 12 · Fri 11 Dec: Bugs and measurements

- [ ] Fix bugs only
- [ ] **FPS / ms measurement:** log frame time to CSV along a fixed route in each level (looking at a wall vs into the grass field vs at all the bots)
- [ ] Draw-call count with and without instancing
- [ ] Release build runs from a clean folder (`resources/`, `levels/`, `scenarios/` next to the exe)
- [ ] Take every report screenshot (before/after with debug toggles, collider view, each level, UI screens)
- [ ] Comment pass on all code

---

### Day 13 · Sat 12 Dec: Report part 1

- [ ] Introduction (~300 words): game, scenarios, levels, frame diagram
- [ ] Technology sections, each half theory and half implementation: data-driven loading, textures + normal mapping, instancing, alpha testing, vertex animation, skinned animation + controller, camera/input, collision, skybox, UI (~2700 words total)
- [ ] Code excerpts as **text**, never screenshots

### Day 14 · Sun 13 Dec: Report part 2

- [ ] Evaluation (~450): frame-time graphs along each route, explain the spikes, instancing comparison
- [ ] Limitations (~250): known bugs, alpha-mip thinning, anything partial
- [ ] Doing it differently (~200): e.g. planned around the brief's checklist from day one, binary level format, UI batching
- [ ] Conclusion (one paragraph)
- [ ] AI disclosure (planning only, and how the plan changed)
- [ ] Word count ≤ 4400 (4000 + 10%)

### Day 15 · Mon 14 Dec: Submit

- [ ] Test the exe on a different machine (or a lab PC)
- [ ] Zip: VS solution, all source, exe + resources, levels, scenarios (or GitHub link). **No roadmap file**
- [ ] README credits third-party code (GEMLoader, stb if approved)
- [ ] **Submit early in the day.** Late = −5 marks per working day, and even a few minutes after the deadline time counts as a day

---

## If you fall behind

Cut in this order: **particles → menu sliders → hot reload / scatter → animation crossfade → variant scenario files.** Never cut a marked technology. A partial version that the report explains still earns marks.

**Stretch, only if ahead** (in value order): GPU timestamp queries per pass → debug views (normals / albedo / wireframe) → shadow mapping with PCF → HDR + bloom → MSAA + alpha-to-coverage.

## Questions for the lecturer (send Day 1)

1. Does AABB for target bouncing and player wall sliding count as "collision detection and response"? yes, but the ray sphere casts are fine (flexibility in marking)
2. Do the animated characters have to be targets/enemies, or could background characters that react to the player count? just animated background objects are fine
3. Is `stb_image` allowed for texture loading? yes, its what he will be using
4. Does the custom UI earn marks, and roughly how much? not really, it only needs to be basic, it will get marks its just not that important

## Requirement checklist (tick when code + screenshot + report section exist)

- [ ] Textured, lit 3D levels: all levels
- [ ] Data-driven level loading: Days 3–4
- [ ] Opaque meshes: Day 3
- [ ] Alpha-tested meshes: Day 6
- [ ] Vertex shader animation: Day 7
- [ ] Instancing: Day 6
- [ ] FPS camera, keyboard + mouse: Day 7
- [ ] Animated characters + animation controller: Days 8–9
- [ ] AABB/OBB collision + response: Days 5, 7
- [ ] Normal mapping: Day 3
- [ ] Effect (skybox / particles): Days 5, 11