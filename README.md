# Realistic Gameplay Overhaul

Version 1.0.12-dev. Native gameplay improvements for Door Kickers 2, with configurable character collision, actions while moving, suppression, contact response, friendly-fire prevention and NPC control.

## Version 1.0.12-dev

- Troopers can walk while putting equipment away and returning to a weapon, including when a cancelled action still has equipment to put away.
- Troopers can walk while switching between primary and secondary weapons. Both options can be toggled independently under Equipment handling.

## Version 1.0.11-dev

- Setting a new pie point or strafe direction after placing a grenade throw or reload replaces the saved look at that position. Later route orders and directly edited copies remain independent.
- With debug logging enabled, PIE-PRESERVE records the source, saved copy and replacement IDs.

## Version 1.0.10-dev

- Troopers recover their active pie point if they lose aim twice after combat during automatic Wait for Clear.

## Version 1.0.9

- Fixed an automatic Wait for Clear or go-code turning into a second pie point when editing aim. The original pie point stays active.

## Version 1.0.8-dev

- Placing a reload or grenade directly on a pie or strafe keeps the look as an editable order. Dragging the grenade updates the same throw. Troopers can turn for the throw and resume their look afterward.

## Version 1.0.7-dev

- Fixed duplicate grenade waypoints and overlapping previews when dragging a grenade target from an existing pie or strafe waypoint.

## Version 1.0.5-dev

- Troopers turn to throw grenades normally and resume their pie point or strafe heading afterward. Edits and cancellations still apply.

## Version 1.0.4

- Troopers start aiming as soon as a moving suppression waypoint activates and stay aimed at the point as firing resumes after a reload.

## Version 1.0.3-dev

- Troopers keep aiming at the suppression point through reloads during moving suppression, even with Reload While Moving off. Retargeting or cancelling updates their aim immediately.

## Version 1.0.2-dev

- Troopers keep their strafe direction or pie point through a reload even when Reload While Moving is off.

## Version 1.0.1-dev

- Troopers keep their strafe direction or follow their pie point while reloading on the move. You can change or cancel the order during the reload.

## Version 1.0.0

- Pause On Contact keeps your previous screen center in view when support reveals an enemy and both points fit. If they can’t both fit, it shows the enemy.
- Open RGO in the mission pause menu to change the same settings available in the Modloader manager.
- Teammates give way to the lead trooper in narrow passages. Followers keep moving through turns, and overlapping teammates can separate at normal speed when Allow separation is enabled.
- Pinned pie targets no longer pulse. Replaced pie points no longer return after the pinned person is evacuated.

## Version 0.5.50-dev

- Pie replacement and evacuation cleanup work with debug logging enabled.

## Version 0.5.49-dev

- Replacing a pie with a pin on an HVT, hostage or civilian retires the superseded pie so it cannot return after extraction.

## Version 0.5.48-dev

- Remove the pulsing overlay from characters targeted by a pinned pie.

## Version 0.5.47-dev

- Open **RGO** in the mission pause menu to configure the overhaul. The same saved settings are available in Modloader.

## Version 0.5.46-dev

- Followers keep moving at squeeze speed while their leader pulls ahead through a turn.

## Version 0.5.45-dev

- When two teammates converge on the same passage, the one ahead goes first. Speed and arrival order break ties.
- The leader keeps moving at full speed past the yielding teammate, including through turns.

## Version 0.5.44-dev

- Overlapping friendlies can pull apart at normal speed when Allow separation is enabled.

## Version 0.5.43

- Fixed a startup failure when Operator Movement Controls loads before Realistic Gameplay Overhaul.

## Version 0.5.42

- Fixed a second pie point appearing when a look edit inherited an automatic A–D go-code. The trooper keeps the original pie and coordination hold.

With debug logging enabled, `HOLD-EDIT` records the owner, hold, incoming look type and go-code, and whether the edit preserved the hold.

## Version 0.5.41-dev

- Preserve pie aim when automatic coordination hands off to a sync waypoint.
- Report how many automatic orders Alt+V and Shift+Alt+V actually clear. Debug logging records why a hold was skipped.

## Version 0.5.40-dev

The Solid Characters hotkey notification uses the same centered positioning as Pause on Contact. No change to collision, hotkeys or settings.

## Version 0.5.39-dev

**Enable debug logging (restart required)** defaults to off. Change it in Modloader under Realistic Gameplay Overhaul, or in the in-game Realistic Gameplay Overhaul settings at the bottom of Pause On Contact. Both menus use the same setting.

Use `PIE-OWNER` to match a trooper name to its ID. `PIE-LOCK` shows acquired, lost and replaced locks with the update phase and front action. `PIE-RECOVERY` reports restorations and reasons for skipping recovery. `PIE-DIVERGENCE` reports each stretch of more than 200 ms of simulation time when weapon aim is over 30 degrees from the active pie without a live combat target. Rapid drag updates are sampled at 100 ms intervals. Visual and lifecycle events continue after the detailed `WAIT-FACING` snapshot limit.

For a missing pie point, use `PIE-LIFECYCLE` and `PIE-VISUAL` in `dk2ml.log` to match the server pie ID to the client action ID. The server logs the automatic wait release, normal native completion, other native end calls, explicit deletion and departure from the action queue. The client logs visual changes, visual removal and waypoint deletion.

## Version 0.5.37

- Fixed suppression availability and moving suppression for firearms with an additional launcher mode. Suppression uses their normal firearm mode; launcher-only weapons remain unchanged.

## Version 0.5.36

- Civilians automatically crouch when you gain control of them. Later manual stance orders remain available.

## Version 0.5.35

- Two moving troopers can squeeze past each other at half squeeze speed. Standing teammates still block passage, and squeezing slows movement again.
- Troopers laying down suppressive fire get the same protection from teammates squeezing past as troopers engaging enemies.
- Repeated contacts reuse pending automatic go-codes, and automatic holds no longer interrupt active suppressive fire.
- Editing a pie point preserves automatic Wait for Clear. Troopers return to their pie aim after losing a combat target.
- Troopers keep their weapons raised when a friendly is hidden behind vision-blocking cover, including closed doors that bullets can pass through.
- Added optional debug logging for Moving Suppression, off by default.

## Version 0.5.25-dev

- Two moving friendly troopers can pass through each other's solid core at half the configured squeeze speed. Standing teammates and engagement protection retain their existing behavior. The standing check uses the same verified game call as native movement.
- Restored the squeeze slowdown that was bypassed after the 1.15 migration.

## Version 0.5.19

- Fixed the aiming-area radius for suppression shots and the in-game preview circle on DK2 1.15.

## Version 0.5.18-dev

- Retired pre-1.15 code paths and reduced routine startup logging.

## Version 0.5.17-dev

- Removed unnecessary DK2 1.15 symbol lookups and verbose throw startup messages.

## Version 0.5.16-dev

- Pie aim diagnostics for automatic holds are now optional and off by default. In Pause On Contact, select Diagnostics > Pie aim diagnostics, or use the Modloader checkbox. Restart the game after changing the setting. The choice persists locally across updates. Gameplay behavior is unchanged.

## Version 0.5.14

- Corrected the package compatibility information for Door Kickers 2 v1.15.

## Version 0.5.13

- Fixed troopers getting stuck on their path when reloading while sprinting. They now slow to a walk during the reload and resume sprinting afterward.
- Restored centered Pause on Contact and gameplay toggle notifications in Door Kickers 2 v1.15.

The sprint reload fix was validated in-game on 0.5.12-dev; 0.5.13-dev removed temporary diagnostics without changing gameplay logic. The 1.15 notification positioning binding initialized successfully; separate visual validation has not been recorded. See [migration status](docs/migration-115.md).

## Version 0.5.9

- Fixed an issue in Door Kickers 2 v1.15 that prevented controlled civilians, surrendered HVTs and freed hostages from moving.

NPC movement and path editing were validated in-game on DK2 1.15 with Modloader 2.0.3. See [migration status](docs/migration-115.md).

## Version 0.5.7

- Added support for Door Kickers 2 v1.15.
- Updated all eight gameplay features for the new game version.
- Existing settings and hotkeys are preserved.

See [migration status](docs/migration-115.md) for technical details.

## Version 0.5.0

- Added Smart Throws (default), with native trajectory checks that automatically restrict movement when needed; Moving and Stationary modes remain available.
- Improved Moving Throws when a path is drawn during an active throw, including the 114-B native path-replacement case.
- Reworked Solid Characters with configurable slow phasing, a friendly solid core, engagement protection and relative movement that preserves shared formation speed.
- Recognized handheld machine guns with magazine capacity of at least 40 rounds bypass the suppression fire-rate cap on 114-B; other firearms retain the cap.
- Fixed temporary crouch restoration during moving reloads; intentional crouching and newer stance orders are preserved.
- Added Shift+Alt+V to clear automatic go-codes only; Alt+V still clears automatic Wait for Clear and go-codes. Manual orders are preserved.
- Refined Friendly Fire Prevention radius and clearance in 0.05 m steps; safe-to-shoot radius ranges from 0.25 to 1.00 m.
- Improved settings organization, tooltips and hotkey assignment; moved FOV preview fading to QOL Tweaks.
- Removed explicit multiplayer exclusions. Multiplayer compatibility remains untested.

The maintainer validated development candidate `1fb91c6fd12a7355fd9f4d2a43a3168759839e13` (0.4.93-dev) on 114-B with Modloader 2.0.2. The local build and regression suite passed, including the reproduced Moving Throws path-replacement fix. In-game Moving and Smart tests passed; the runtime log specifically confirmed the detached waypoint case in Moving mode. Stable native source changes only the manifest version. Build and smoke-test the stable artifact locally before publishing.

## Compatibility

- Requires Door Kickers 2 1.15 and DK2 Modloader 2.0.3 (API v3).
- Multiplayer compatibility has not been tested. Features requiring a local authoritative server may only operate on the host.
- Settings are available in the Modloader manager. QOL Tweaks 0.4.0 exposes the six focused tabs through the shared Rake5000 settings window.
- If using QOL Tweaks, update both together: FOV preview fading is now exclusively provided by QOL Tweaks. Realistic Gameplay Overhaul can also run independently.
- Remove old standalone copies of suite components. Fully restart DK2 after updating.

## Features

| Feature | Description |
| --- | --- |
| Friendly Fire Prevention | Prevents friendly-fire obstructions and protects HVTs from trooper bullets. Configurable safe-to-shoot radius and clearance. |
| Solid Characters | Configurable collision and squeezing with a solid core for standing friendlies. Two moving troopers can pass through the core at half squeeze speed. Engagement protection and formation speed matching still apply. |
| Reload While Moving | Alt+R toggle. Troopers can reload while walking; sprinting slows to walking during reloads and resumes afterward. Moving reloads preserve intentional crouching and restore standing after temporary automatic crouching. |
| Moving Throws | Alt+F toggle; Stationary, Moving or Smart mode (default Smart, with native trajectory validation). Configurable detonation waiting (off by default while enabled), and independent distance-based throw spread. |
| Moving Suppression | Suppress an area while walking until the next action waypoint. Another suppression waypoint retargets. Supports primary and secondary firearms. |
| Increased Suppression | Adjustable global near-miss suppression and suppressive-fire buildup, affecting both sides independently of Moving Suppression. |
| Pause On Contact | Automatically pause on newly detected enemy contacts, with configurable feedback, adaptive camera framing and zoom, and automatic Wait for Clear coordination. |
| Clear Automatic Holds | Alt+V clears automatic Wait for Clear and go-codes; Shift+Alt+V clears automatic go-codes only. Manual orders remain. |
| Pie Targeting | Extend native pie tracking to visible civilians, VIPs and HVTs. FOV preview fading is a separate QOL Tweaks feature. |
| NPC Control | Control eligible HVTs, civilians and freed hostages; configurable ownership range and troops-list visibility. Civilians crouch when control is acquired. Cuffed control is permanent; uncuffed control requires qualifying operator sight. |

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

The firing limit applies only to managed suppression, not normal fire. Recognized handheld machine guns with magazine capacity of at least 40 rounds bypass the cap; mounted weapons and smaller magazines are not exempt. Slower guns retain their natural firing rate. The radius controls the aiming area, not the suppression-effect radius. The two global intensity controls have their own Increased Suppression section. Existing valid saved settings are preserved.

## NPC Control defaults

- HVTs, civilians and freed hostages: enabled.
- Control distance: 10.0 m (1.0-30.0 m in 0.1 m steps).
- Unlimited distance: off; apply distance limit during retention: on.
- Show HVTs and freed hostages in troops list and cycling: on; civilians: off.

## Build and test

On 64-bit Windows, install Zig or pass the path to an existing Zig executable. From a clean checkout run:

```powershell
./build.ps1 -Zig zig -RunTests
```

The build produces `build/Rake5000GameplayTweaks.dll`. The checked-in native instruction bridges and test fixtures allow offline regressions without game files. Offline initialization against the matching game and PDB and in-game validation are separate checks.

Deployment uses the local maintenance scripts, which build, test, stage and validate the native DLL against the installed game before deployment. For routine maintainer updates, use `Update DK2 Mods.cmd`. GitHub hosts source and version history; normal builds and deployments run locally. The GitHub workflow is manual-only.

## Release and development channels

`main` contains Workshop-ready releases; `dev` contains development candidates. Installers select the highest version on these branch heads, preferring the stable release over a development build with the same version number. Experimental branches are excluded from automatic selection. See Git commit history for detailed development and previous release notes.

## Known limitations

- Multiplayer compatibility remains untested.
- Automatic Wait for Clear / coordination can intermittently exhibit a remaining aim deviation ([#24](https://github.com/rake5000/dk2-backlog/issues/24)).
- Some Project ARES weapon animations have a cosmetic aiming offset during sideways Moving Suppression ([#34](https://github.com/rake5000/dk2-backlog/issues/34)). No experimental native animation workaround is included.

## License

Rake5000 source, tests, build scripts and original mod files use [PolyForm Noncommercial 1.0.0](PolyForm-Noncommercial-1.0.0.txt). See [LICENSE](LICENSE) for the required copyright notice. The bundled DK2 Modloader SDK headers and derived SDK declarations retain their MIT license (see [enemy_autopause/sdk/LICENSE](enemy_autopause/sdk/LICENSE) and [friendly_fire_prevention/sdk/LICENSE](friendly_fire_prevention/sdk/LICENSE)). Third-party code and assets retain their respective licenses.
