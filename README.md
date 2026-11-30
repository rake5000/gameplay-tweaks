# Gameplay Tweaks

Rake5000's native Door Kickers 2 gameplay improvements. Current version: 0.3.0.

## Compatibility

- Workshop package targets Door Kickers 2 1.13.
- Requires DK2 Modloader with API v3. The 1.13 port was tested with Modloader 2.0.2.
- The source retains native support for both game builds 112 and 113. The 1.13 package declares game version 113; an older game may reject that package metadata.
- NPC Control is available in the 1.12 code path only. It is not enabled on 1.13.
- Settings are available in the Modloader manager. Compatible QOL Tweaks versions also expose them through the shared Rake5000 settings window.
- Remove old standalone copies of suite components before loading this suite.

## Features

| Feature | Description |
| --- | --- |
| Friendly Fire Prevention | Prevents friendly-fire obstructions and protects HVTs from trooper bullets. |
| Solid Characters | Character collision and separation. |
| Reload While Moving | Standing troops can reload while walking; sprinting slows to walking during reloads. |
| Moving Throws | Continue walking during ordinary hand throws; optional distance-based throw spread. |
| Moving Suppression | Suppress an area while walking until the next action waypoint. Another suppression waypoint retargets. Supports primary and secondary firearms. |
| Increased Suppression | Adjustable global near-miss suppression and suppressive-fire buildup, affecting both sides independently of Moving Suppression. |
| Pause On Contact | Automatically pause on newly detected enemy contacts, with configurable feedback. |
| Pie Targeting | Extend native pie tracking to visible civilians, VIPs and HVTs. |
| NPC Control | Not available on DK2 1.13. |

## Moving Suppression defaults

| Setting | Default | Range |
| --- | --- | --- |
| Enable moving suppression | On | On/off |
| Allow suppressive fire with all firearms | On | On/off |
| Minimum target distance | 1.0 m | 0.1-2.5 m, 0.1 m steps |
| Aiming-area radius | 0.2 m | 0.1-0.9 m, 0.1 m steps |
| Suppression fire-rate limit | 5 rounds/sec | 0-25, integers; 0 = unlimited |
| Near-miss suppression | 4 | 1-10 |
| Suppressive-fire buildup | 50/sec | 25-100/sec, 5/sec steps |

The firing limit applies only to managed suppression, not normal fire. Slower guns retain their natural firing rate. The radius controls the aiming area, not the suppression-effect radius. The two global intensity controls have their own Increased Suppression section. Existing valid saved settings are preserved.

## Build and test

On 64-bit Windows, install Zig or pass the path to an existing Zig executable. From a clean checkout run:

```powershell
./build.ps1 -Zig zig -RunTests
```

The build produces `build/Rake5000GameplayTweaks.dll`. The checked-in native instruction bridges and test fixtures allow offline regressions without game files. Offline initialization against the matching game and PDB and in-game validation are separate checks.

The user confirmed Moving Suppression execution, pistol support, aiming radius, rate limiting, moving trajectory visualization and menu changes on DK2 1.13 in 0.2.46-dev. Version 0.3.0 retains those mechanics, sets the default rate to 5 rounds/sec and removes temporary runtime diagnostics.

Deployment uses the local maintenance scripts, which stage and validate the native DLL against the installed game before deployment. See commit history for detailed port notes.
