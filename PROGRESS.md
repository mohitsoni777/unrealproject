# Development Progress

Living document. Claims here are backed by a build, a run, or a measurement.

## Ground truth

- Engine: UE 5.4 (patched for Xcode 26, see `docs/ENVIRONMENT.md`)
- Hardware: Intel i7-9750H + **Radeon Pro 5500M, 4 GB VRAM**, 32 GB RAM
- Performance claims only from measured output on this machine

## Status

| Phase | Scope | State |
| --- | --- | --- |
| 1 | Verify engine, toolchain, MCP, hardware | done (3 blockers found + fixed) |
| 2 | Project architecture | done for the slice |
| 3 | Playable city district | **working** — `DistrictCity` renders |
| 4 | Player movement, camera, interaction | **working, verified** |
| 5 | Vehicles and traffic | not started |
| 6 | NPC AI | not started |
| 7 | Missions | not started |
| 8 | World Partition expansion | level is WP; not spread yet |
| 9 | Weather, audio, menus | not started |
| 10 | Profile, optimize, package | FPS measurement in progress |

## Verified gameplay (Play In Editor, simulated input)

| Action | Evidence |
| --- | --- |
| Spawn + fall to ground | Z 150 → 90.1, `MovementMode: Walking` |
| Walk / run | moved 824 cm in 2 s, velocity 410 → 600 cm/s |
| Sprint (Shift + W) | velocity **630 cm/s**, above the 600 run cap (ramping to 900) |
| Jump (Space) | Z 105 → 232, vertical velocity 487 cm/s, `Falling` |
| Crouch (Ctrl) | capsule lowered (Z 105 → 57), `Crouching: true`, speed 200 cm/s |

## Interface (Slate, no widget assets)

| Screen | Contents | State |
| --- | --- | --- |
| Main menu | Title, Play / Settings / Quit, control legend | live at startup (`IsMenuOpen()` true, game paused) |
| Pause menu | Esc during play: Resume / Settings / Main Menu / Quit | wired |
| Settings | Quality preset Low→Ultra (real `sg.*` scalability groups + resolution scale), mouse sensitivity | applies immediately, persists to `GameUserSettings.ini` |
| HUD | Health, stamina, objective tracker with live distance, minimap, speedometer, interaction prompt | rendering |

The minimap is drawn with Slate primitives from the city generator's own block
grid — no render target, no texture, no second scene render.

The objective system is real gameplay, not a placeholder: `AOWGameMode` arms three
checkpoints on the road grid, shows a marker for the current one only, checks the
distance on a 0.2 s timer and advances when the player arrives.

## Measured performance (Unreal FPS chart, `DistrictCity`, PIE)

Captured with `StartFPSChart` / `StopFPSChart` while the game ran unpaused:

| Metric | Value |
| --- | --- |
| Resolution | **3584 × 2240** (PIE at full retina window size — 8.0 MP) |
| Average frame rate | **20.6 FPS** |
| Average GPU frame time | **46.7 ms** |
| Average GameThread frame time | 8.4 – 9.2 ms |
| Average RenderThread frame time | 0.33 ms |

Reading: the GPU is the whole cost and the CPU has large headroom (9 ms game
thread would allow >100 FPS). The frame is 8 megapixels — 3.9× the pixel count of
1920×1080. **A 1080p measurement has not been taken yet**; the PIE window size is
editor-controlled and `r.SetRes` / `r.ScreenPercentage` do not change it, so the
1920×1080 figure still has to be measured properly rather than extrapolated.

## Two bugs that cost the most time (both non-obvious)

### 1. Empty levels do not render at all (root cause of every black screen)

Every screen was black — no city, no sky, not even an engine cube. It was not our
assets, materials, renderer settings, GPU or memory:

- level created with `LevelEditorSubsystem.new_level()` → nothing renders (lit,
  unlit and wireframe all black); reproduced in a **separate clean project**
- level created from a **template**
  (`new_level_from_template(..., "/Engine/Maps/Templates/OpenWorld")`) → renders
  perfectly

**Rule for this project: never build a gameplay level with `new_level()`. Create
it from a template.** `DistrictCity` is a World Partition level created from the
OpenWorld template with the template terrain removed — which the open-world brief
needs anyway.

### 2. PlayerController tick disabled = no input, ever

`AOWPlayerController` set `PrimaryActorTick.bCanEverTick = false` (following the
"avoid Tick" rule). But `APlayerController::TickActor` is exactly what calls
`TickPlayerInput`, which processes the input stack and fires Enhanced Input
bindings.

Result: keys arrived (`InputKey W event=0` logged), 9 mappings applied, 8 actions
bound — and nothing ever fired. Fixed by enabling tick on the controller only.
The "avoid Tick" rule still holds for the character and its components.

## Content

- `Content/Characters/Mannequins` — engine mannequin rig + locomotion animations
- `Content/Vehicles/SportsCar` — Chaos-ready car (mesh + physics asset)
- `Content/Environment/Kit` — 7 modular pieces authored in Blender via MCP and imported
- `Content/Maps/DistrictCity` — playable World Partition district (279 instanced pieces)

## Remaining known issues

- Diagnostic `[OWInput]` log lines are still in `OWPlayerController` (bounded
  budgets, so they stop after a few events). Remove them once input is signed off.
- 1080p performance measurement still outstanding (see above)
- `bUsedWithInstancedStaticMeshes` MapCheck warning persists on the Blender
  materials (rendering is correct in the editor; must be re-verified in a packaged build)
- Occasional `LogMetal: Timed out while waiting for GPU to catch up` under load
- Prior GPU-timeout crashes in TSR and auto-exposure; both disabled
  (`r.AntiAliasingMethod=2`, `r.DefaultFeature.AutoExposure=False`)
