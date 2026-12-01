# unrealproject

A third-person open-world game built in **Unreal Engine 5.4** with C++ — a playable
city district vertical slice: character movement, procedural city, Slate interface,
and checkpoint objectives.

## Current state

| System | Status |
| --- | --- |
| Third-person character (walk / run / sprint / jump / crouch) | working, verified |
| Third-person camera with lag and control rotation | working |
| Health + stamina (timer-driven, no Tick) | working |
| Interaction system (interface + 10 Hz focus trace) | working |
| Procedural city district (279 instanced pieces from a Blender kit) | working |
| Slate interface: main menu, pause menu, live settings, HUD, minimap | working |
| Checkpoint objectives with live distance in the HUD | working |
| Vehicles, NPCs, traffic, missions, audio, packaging | not started |

## Requirements

- Unreal Engine **5.4**
- Xcode command line tools (`xcode-select --install`)
- Blender **4.5 LTS** — only needed to re-export art

## Getting it running

1. Install Unreal Engine 5.4 via the Epic Games Launcher.
2. Clone this repository.
3. **Apply the two patches** — see [`RESTORE.md`](RESTORE.md):
   - engine `Apple_SDK.json` (required if your Xcode is newer than 16.9)
   - the UnrealMCP plugin compatibility fixes in `docs/patches/plugin/`
4. Open `unrealproject.uproject`, let it compile, press **Alt+P**.
5. Play: **WASD** move, **Shift** sprint, **Space** jump, **Ctrl** crouch,
   **E** interact, **Esc** menu.

## Layout

```
Source/unrealproject/
  Character/     character, camera boom, vitals component
  Interaction/   interactable interface + focus component
  World/         procedural city district generator
  UI/            Slate screens (menus, settings), HUD, minimap
  Core/          game mode, checkpoint objectives
  Player/        player controller (input + screen flow)
Config/          renderer + input settings tuned for a 4 GB mobile GPU
Content/         district level, Blender kit, mannequin, Chaos car
Blender/         kit source: .blend, .fbx export, generation script
docs/            environment notes, restore guide, patches
```

## Two pitfalls worth knowing

1. **Never create a level with `LevelEditorSubsystem.new_level()`.** Such levels
   render nothing at all — lit, unlit and wireframe are black, even with stock
   engine settings and engine-default content. Create levels from a template
   (`DistrictCity` comes from the OpenWorld template).
2. **The PlayerController must tick.** `APlayerController::TickActor` is what calls
   `TickPlayerInput`; disabling actor tick makes every key event arrive and do
   nothing. The "avoid Tick" rule applies to the character, not the controller.

Both are documented with the evidence in [`PROGRESS.md`](PROGRESS.md).

## Measured performance

Unreal FPS chart on a Radeon Pro 5500M (4 GB), PIE at 3584×2240:

- 20.6 FPS average — GPU frame time 46.7 ms, GameThread 9.2 ms
- GPU-bound at 8 megapixels; 1080p has not been measured yet

TSR and auto-exposure are disabled (`DefaultEngine.ini`) because both caused hard
Metal GPU-timeout crashes on this GPU.

## Licence note

This repository is **private**: `Content/Characters/Mannequins` and
`Content/Vehicles/SportsCar` are Epic's template assets, licensed for use in Unreal
projects — not for redistribution.
