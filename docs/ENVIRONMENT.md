# Environment & Toolchain Notes

Facts measured on this machine, not assumed.

## Hardware

| Item | Value |
| --- | --- |
| CPU | Intel Core i7-9750H (6 cores / 12 threads, 2.6 GHz base) |
| GPU | AMD Radeon Pro 5500M — **4 GB VRAM** (Metal) |
| iGPU | Intel UHD 630 (not used for rendering) |
| OS | macOS 26 (Darwin 25) |
| Free disk | ~12 GB at start (see Disk Budget) |

**This is the binding constraint for the whole project.** 4 GB VRAM cannot hold a
dense Lumen/Nanite city. Performance targets are set against this GPU and are
reported from real measurements only.

## Software

| Tool | Version | Status |
| --- | --- | --- |
| Unreal Engine | 5.4 (`/Users/Shared/Epic Games/UE_5.4`, 55 GB) | installed |
| Xcode | **26.0** (clang 17) | installed |
| Blender | 4.5.16 LTS | installed |
| UnrealMCP plugin | bundled in `Plugins/UnrealMCP` | **patched for 5.4**, see below |

## Blocker 1 — Xcode 26 vs UE 5.4 (worked around)

UE 5.4's own `Engine/Config/Apple/Apple_SDK.json` declares supported Xcode
`14.1.0 – 16.9.0`. Xcode 26 is outside that range and the editor refuses to
build.

Two options existed: install Xcode 15/16 (~25–40 GB, impossible on 12 GB free)
or widen the declared range. Verified empirically that **clang 17 compiles UE 5.4
engine and game code correctly** — the build ran to 110/114 files with zero
compiler-level errors attributable to the toolchain.

Change applied (reversible):

```
/Users/Shared/Epic Games/UE_5.4/Engine/Config/Apple/Apple_SDK.json
  "MaxVersion": "16.9.0"  ->  "26.9.0"
Original kept at Apple_SDK.json.bak-unrealproject
```

Revert with:
`cp ".../Apple_SDK.json.bak-unrealproject" ".../Apple_SDK.json"`

Caveat: this is an engine-wide change, not project-local. Any other UE 5.4
project on this machine now also accepts Xcode 26 — which is desirable here, but
should be known.

## Blocker 2 — UnrealMCP plugin did not compile on 5.4 (fixed)

The bundled plugin is written for newer engines and used four post-5.4 APIs
without version guards. Patched in place under `Plugins/UnrealMCP/Source`:

| File | Change |
| --- | --- |
| `UnrealMcpRql/Private/UnrealMcpRqlGameplayTags.cpp` | `DeleteTagsFromINI` → `DeleteTagFromINI` before 5.5 |
| `UnrealMcpRql/Private/UnrealMcpRqlTypes.cpp` | `UNREALMCP_ELEMENT_SIZE()` macro: `ElementSize` before 5.5, `GetElementSize()` after; added `Misc/EngineVersionComparison.h` |
| `UnrealMcpEditor/Private/Tools/UnrealMcpScreenshotTools.cpp` | minimized-window check: 5.4 has no public `UseSeparateRenderTarget` |
| `UnrealMcpFab/Private/UnrealMcpFabModule.cpp` | `IEOSSDKManager::OnPlatformCreated` guarded out before 5.5 (Fab sign-in falls back to the platform scan); added `Misc/EngineVersionComparison.h` |

All guards follow the plugin's existing `UE_VERSION_OLDER_THAN` convention, so
they are harmless on the newer engines the plugin was written for.

**If the plugin is ever reinstalled or updated, these four patches are lost and
must be reapplied.**

## Disk Budget

UE C++ `Intermediate/` plus the editor's shader DDC needs several GB. With 12 GB
free this is tight. Reclaimable if needed (user decision, listed largest first):

| Path | Size | Safe to delete? |
| --- | --- | --- |
| `~/Downloads` | 18 GB | user's files — never touched automatically |
| `~/Library/Developer/CoreSimulator` | 14 GB | yes, Xcode rebuilds simulators |
| `~/Library/Developer/Xcode/DerivedData` | 5.4 GB | yes, regenerates |
| `~/Library/Caches` | 4.6 GB | mostly yes |

## First editor launch

A cold first launch compiles the full shader cache with 9 workers. On this CPU it
takes tens of minutes and is a one-time cost (results land in the DDC). Later
launches recompile only what changed.
