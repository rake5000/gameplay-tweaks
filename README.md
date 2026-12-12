# Rake5000 Gameplay Tweaks

Rake5000's native Door Kickers 2 gameplay improvements, version 0.4.65-dev.

## Compatibility

- Package targets Door Kickers 2 1.14.
- Requires DK2 Modloader with API v3. The 1.14 port was validated with Modloader 2.0.2.
- The source contains separate native bindings for 112, 113, 114-A and 114-B (the silent 1.14 update). The 1.14 package declares game version 114; an older game may reject that package metadata.
- Multiplayer compatibility has not been tested. Features requiring a local authoritative server may only operate on the host.
- Settings are available in the Modloader manager. Compatible QOL Tweaks versions also expose them through the shared Rake5000 settings window.
- Remove old standalone copies of suite components before loading this suite.

## Features

| Feature | Description |
| --- | --- |
| Friendly Fire Prevention | Prevents friendly-fire obstructions and protects HVTs from trooper bullets. |
| Solid Characters | Character collision and separation. |
| Reload While Moving | Configurable Alt+R toggle. Standing troops can reload while walking; sprinting slows to walking during reloads. On 114-B, troopers can keep crouch-walking through planned reload waypoints. |
| Moving Throws | Continue walking during hand throws; separate regular (on) and angled (off) preferences, Alt+F master toggle, configurable detonation waiting (off by default while enabled), and independent distance-based throw spread. |
| Moving Suppression | Suppress an area while walking until the next action waypoint. Another suppression waypoint retargets. Supports primary and secondary firearms. |
| Increased Suppression | Adjustable global near-miss suppression and suppressive-fire buildup, affecting both sides independently of Moving Suppression. |
| Pause On Contact | Automatically pause on newly detected enemy contacts, with configurable feedback, adaptive base-game camera framing and zoom, and automatic Wait for clear coordination. |
| Clear Automatic Holds | Configurable Alt+V shortcut to clear Gameplay Tweaks’ automatic Wait for Clear and go-code holds in 114-B missions; Shift+Alt+V clears automatic go-codes only. |
| Pie Targeting | Extend native pie tracking to visible civilians, VIPs and HVTs. Full-brightness preview is provided independently by QOL Tweaks 0.3.35 or newer. |
| NPC Control | Control eligible HVTs, civilians and freed hostages; configurable ownership range and troops-list visibility. Cuffed control is permanent; uncuffed control requires qualifying operator sight. |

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

The 1.14 port retains the 1.13 gameplay behavior and adds version-specific native bindings. Version 0.4.0 removes verbose development diagnostics while retaining startup confirmations, compatibility checks, error logging and regression tests.

0.4.1-dev preserves the earlier source baseline and adapts native contracts for 114-B, including the outlined NPC, movement, suppression, throw and UI functions. No gameplay setting changes are intended.

0.4.2-dev adds a 114-B-only native hostage evacuation handoff: release the manual-route override at CmdEvacuate and allow the original AI command to execute. In-game verification pending.

0.4.3-dev corrects the 114-B hostage self-command wheel to select native AI evacuation action 0x31 rather than trooper-to-hostage action 0x2d. Stop Following remains 0x30. Preserves the 0.4.2-dev native AI handoff; earlier build paths unchanged. In-game verification pending.

0.4.4-dev preserves native self-evacuation and synchronizes the retired manual path once, before the next native NPC Think, outside the evacuation action handler. New manual/follow orders supersede pending synchronization. Earlier builds unchanged. In-game verification passed on 114-B.

0.4.5-dev changes the display name to Rake5000 Gameplay Tweaks in the native plugin manifest and Workshop mod.xml; DLL name, settings storage, Workshop ID, and gameplay implementation remain unchanged.

Deployment uses the local maintenance scripts, which build, test, stage and validate the native DLL against the installed game before deployment. GitHub hosts source and version history; normal builds and deployments run locally. The GitHub workflow is manual-only. See commit history for detailed port notes.

## Release and development channels

`main` contains Workshop-ready releases; `dev` contains validated development candidates. Installers select the highest version on these branch heads, preferring the stable release over a development build with the same version number. Experimental `test/*` branches are excluded from automatic selection. Exact candidate validation remains mandatory before promotion; the installer must not silently fall back to an older version.

0.4.5 is the release of the 0.4.5-dev display-name update, retaining the user-confirmed 0.4.4-dev gameplay behavior.

0.4.7 lets a trooper begin walking during an ordinary stationary grenade throw when a move is queued during the animation. If the move begins with a Run waypoint, the trooper walks while throwing and the game starts the queued run after the throw. On 114-B, Run on the active grenade waypoint is deferred until the throw and weapon restore finish. This covers the wheel button and the QOL G hotkey, which share the same native event. Run on a separate path waypoint retains its normal behavior. The launch position follows the trooper without retargeting the throw. In-game testing on 114-B confirmed walking after a move is queued during a stationary throw, Run placed directly on the trooper during the throw, and Run placed on the path before the throw begins.

0.4.6 relocates `DK2FriendlyFiringLanes.ini` to the Friendly Fire Prevention Modloader configuration directory. An existing game-root INI is migrated when no destination file exists; existing destination settings are never overwritten. No other gameplay behavior changes. The 0.4.6-dev candidate passed local regression and exact-build validation and all seven in-game acceptance checks on 114-B.

0.4.8 makes Moving Suppression's aiming radius affect the area of fire while retaining the game's weapon and trooper spread. Friendly Fire Prevention keeps the weapon raised when a visible HVT blocks a shot, allows fire over crouching HVTs at another target, and ignores HVTs screened by solid cover. Reloading on the move retains upper body turning and clears the reload icon on completion. The brief stop at a planned reload waypoint remains a known issue.

0.4.9-dev adds optional minimum-pan contact framing and optional zoom-out fallback. The selected enemy uses the established nearest-to-camera policy; its nearest living controllable actual spotter is selected from the server visibility list, regardless of Wait for clear. Both new options default on; turning off Keep spotter in frame restores legacy enemy-centered pan. Uses the 114-B native camera movement queue and the optional new Tactical Orbit Camera contact framing export; older TOC builds retain legacy pan. Camera projection/spotter integration and stock zoom behavior require local exact-build and in-game validation. No continuous camera takeover or replay changes. This candidate ports the original contact-framing change onto the 0.4.8 release, retaining the intervening 0.4.7 and 0.4.8 improvements.

0.4.12-dev adds a Camera framing mode selector to Pause On Contact: Minimum movement (default), Balanced, Enemy-biased (70% toward enemy), Enemy-focused, and Enemy only (legacy). The first four use the same minimum zoom and viewport constraints; their preferred focal point differs. Existing KeepSpotterInFrame settings migrate automatically; AutoZoomOut remains independent. TOC 1.0.20-dev supports all modes via a new export; older TOC uses the previous minimum movement integration. Native and in-game validation pending.

0.4.13-dev prevents vertical character cropping in the four dual-character contact framing modes by fitting each entity origin and a point 1.9 m above it. Balanced and enemy-weighted preferences use torso height (1.0 m). When both cannot fit, prioritize the enemy's vertical extent, then its torso. Enemy only, settings, camera limits and existing transitions remain unchanged. Pair with Tactical Orbit Camera 1.0.21-dev for the new height-aware behavior while TOC owns the camera. Focused shared C tests passed on Linux; Windows and in-game validation pending.

0.4.14-dev adds temporary CONTACTCAM diagnostics for native camera framing. Logs spotter selection, guard failures, solver output, requested position, and four timed observations of the actual camera. No framing behavior changes. Remove the diagnostics after resolving the native camera issue.

0.4.15-dev fixes native stock-camera contact framing on exact 114-B. Archived EXE/PDB evidence: Camera::MoveToPoint_Add (RVA 1a1aa0) queues m_pos, Camera::Update (1a1ba0) applies normal beauty-mode rotation, Matrix::ToRotation (233ec0) constructs that rotation, and GameClient::UpdateCamera sets near clipping from actual camera height. The stock adapter solves pan and zoom in the native base coordinate space, including the zoom-dependent beauty transform and raw camera bounds. Genuine freelook still retains the previous fallback. Enemy-only native centering uses the corrected base coordinates without changing base zoom. TOC, shared solver and older native paths are unchanged. Existing CONTACTCAM diagnostics retained until in-game confirmation. Focused stock model tests (500 generated arrangements and logged contact geometry, with a rotation test double) passed on Linux; Windows build, native initialization and in-game movement/collision behavior remain to be tested.

0.4.16-dev adds temporary CONTACTROUTE diagnostics before camera dispatch, including enemy and selected spotter IDs, lookup outcome and TOC adaptive/legacy results. No camera or contact behavior changes. Pair with Tactical Orbit Camera 1.0.22-dev for the corresponding TOCCAM trace.

## License

Rake5000 source, tests, build scripts and original mod files use [PolyForm Noncommercial 1.0.0](PolyForm-Noncommercial-1.0.0.txt). See [LICENSE](LICENSE) for the required copyright notice. The bundled DK2 Modloader SDK headers and derived SDK declarations retain their MIT license (see [enemy_autopause/sdk/LICENSE](enemy_autopause/sdk/LICENSE) and [friendly_fire_prevention/sdk/LICENSE](friendly_fire_prevention/sdk/LICENSE)). Third-party code and assets retain their respective licenses.

0.4.21-dev adds independent regular and angled Moving Throws settings (angled defaults off), a configurable Alt+F master toggle and the existing centered toggle notification. Settings apply to new throws; started throws finish consistently. Includes the 114-B NPC evacuation-to-manual route fix and native deletion of pie commands targeting rescued NPCs; removes the unused pie replacement hooks and successful-deletion debug traces. Smart Throws is deferred. Local build and in-game validation pending.

0.4.22-dev separates the native detonation wait from Moving Throws. Wait for detonation defaults off and applies to eligible regular and angled throws independently of the movement settings. When on, the native fuse wait and subsequent continuation remain in charge; when off, completion skips the wait only after verified release and completion of the native throw command queue. Active throws keep their original movement and wait policies. Local build and in-game validation pending.

0.4.23-dev makes every Gameplay Tweaks hotkey independently configurable in the Modloader manager: Pause On Contact (Ctrl+P), automatic Wait for clear (Ctrl+Shift+P), Solid Characters (Ctrl+B), and Moving Throws (Alt+F). Each has a separate base-key picker and exact modifier selector, including Disabled. Existing Moving Throws ToggleKey settings are retained. The shared in-mission settings display the current chords; module reset restores defaults. Local compilation and in-game validation pending.

0.4.24-dev adds QOL-style full-chord assignment buttons to the shared in-mission Gameplay Tweaks settings for all four hotkeys. Click the binding and press the desired chord; Escape cancels and unmodified Backspace/Delete disables the binding. Capture is limited to the visible settings page while the game menu is open and focused. The Modloader settings and in-mission controls use the same persistent values. Local compilation and in-game validation pending.

0.4.25-dev adds a configurable Alt+R toggle for Reload While Moving, using the shared Gameplay Tweaks hotkey handler, both settings menus, persistent key/modifier preferences, reset-to-default support, and the same centered ON/OFF notification as Moving Throws. The toggle uses the existing reload enable/disable behavior; no new reload mechanics. Local compilation and in-game validation pending.

0.4.26-dev fixes partial ("???") contact camera framing on 114-B. The native Human_Server::OnVisEntityInView callback's partial-spotting branch sets target m_wasPartiallySpottedThisFrame before bypassing m_entitiesInView. An optional exact-build-guarded read-only hook records the first native flag transition and its actual observer ID. If ordinary visibility lookup fails and the client identifies a partial contact, the camera can use a living controllable observer from a matching recent native record (up to 1000 simulation ms; matching mission/server and target identity). No nearest-unit inference, no TOC changes, no change to automatic Wait for clear. Temporary CONTACTROUTE/TOCCAM traces retained; focused cache tests passed on Linux, native hook and in-game validation pending.

0.4.27-dev removes the temporary contact-routing and native-camera diagnostics after in-game validation of 0.4.26-dev with Tactical Orbit Camera enabled and disabled: six partial and two identified contacts, eight adaptive zoom-outs, fresh native observer evidence from two troopers, and successful contacts after a mission restart. Framing, observer cache, guards, automatic Wait for clear, and other features remain unchanged. Startup compatibility reporting retained; clean build and smoke test pending.

0.4.28-dev is a temporary 114-B pie lifecycle diagnostic candidate. PIE-TRACE logs native create/edit/delete, client path notification and server path modification with owner action-list snapshots. No intentional gameplay changes. Remove the trace after diagnosis. Local compilation and runtime validation pending.

0.4.29-dev corrects automatic wait/coordination placement at an exact route endpoint: use the terminal cursor index instead of the incoming segment, so the hold sorts after previously planned final-vertex actions. Keep endpoint arc-length and duplicate detection consistent. PIE-TRACE remains available for runtime validation. The native execution and manual pie replacement behavior still require in-game confirmation.

0.4.30-dev updates Contact defaults: auto-pause/sound/pan/auto-zoom/wait/coordination enabled, text disabled, 0.5 s unpause delay, Enemy-focused framing, 3.0 m nearby radius, Delta coordination, both travel distances 0.3 m. Delay max 3 s, travel max 1 m, radius and both travel distances snap to 0.1 m in both menus and on load. Spotter travel min 0.1 m; teammate travel min 0 m. Saved preferences are retained within these constraints, including legacy camera settings; reset applies new defaults. Contact binding buttons move right; remove the redundant go-code hint. No changes to the preceding wait placement candidate or PIE-TRACE.

0.4.31-dev is the clean release candidate. In-game validation of 0.4.29-dev on 114-B confirmed that the O-created pie (ID 83, index 44) is natively deleted before the automatic endpoint hold (ID 92, index 45) becomes the remaining look action. The user confirmed that the original issue no longer occurs with automatic Wait for clear enabled. Remove all five temporary PIE-TRACE observer hooks and their logging; restore pie_targets.c exactly to its pre-diagnostic source, including the independent NPC evacuation deletion fix and compatibility guards. Preserve endpoint ordering, regression tests and the 0.4.30-dev Contact settings changes. Clean local build, regression suite and smoke test remain pending; not yet promoted to main or Workshop.

0.4.32-dev makes Moving Throws a true master switch: when OFF, new throws use native movement and detonation waiting regardless of stored subordinate preferences; already-started actions retain their latched policy, grenade inaccuracy remains independent. In-mission child controls are indented and disabled when supported, otherwise shown as inactive read-only values. The Modloader API does not expose conditional disabling; it labels dependent preferences explicitly. Contact coordination distances use integer decimetre ticks in both menus, with metre display in mission when the native NoInput slider flag is available and dm in the Modloader menu. Older ImGui builds without S32 enum binding retain rounded float in-mission controls. Existing INI keys/units and defaults remain unchanged. Regression tests extended; native build and runtime UI validation pending.

## 0.4.32 release

Promotes the user-confirmed 0.4.32-dev candidate after in-game validation on 114-B and user-reported Workshop publication. Adaptive base-game camera pan and zoom with five framing modes and partial-contact support; crouch-walking through planned reloads; configurable moving throws including optional angled throws and detonation waiting; five configurable toggle hotkeys in both settings menus; NPC evacuation/path and pinned-pie cleanup fixes; automatic Wait for clear endpoint ordering and stepped coordination distances. Known limitations: angled moving throws can hit nearby obstacles and default off; combined door-opening and grenade-throw orders retain vanilla behavior; compatibility with other third-party free-camera implementations is not established. No gameplay source changes beyond the stable manifest version in this promotion.

## 0.4.33-dev
Fixes stationary grenade throws with an ordinary preplanned walking route (rake5000/dk2-backlog#20). Movement eligibility no longer depends on a queued Run; existing per-update path, command ownership and next-action guards remain in place. Regular/angled preferences and native detonation waiting are unchanged. Regression coverage extended; local build and in-game validation pending.

## 0.4.34-dev
Diagnostic follow-up for backlog #20: no additional movement-state eligibility restrictions. Explicit regression coverage for crouch stance preservation during stationary and moving throws. Temporary bounded THROW-TRACE logging captures native start flags, first eligible movement, first blocked path boundary and observed crouch animation pair. Retains the existing next-action boundary guard and exact standing clip whitelist until native behavior is verified. Local compilation and 114-B runtime validation pending.

## 0.4.35-dev
The 0.4.34-dev runtime log confirms the native crouched throw animation pair on 114-B: walk_crouch / crouch_walk_weaponless with an existing mask, paired with an unmasked grenade_throw_top_right clip. Extend the existing scoped animation blend to this exact crouch gait/locomotion combination, retaining all mask and additive guards. The stationary crouched throw in the log had an exhausted server route (139/139) and no eligible movement trace; the cause of the reported delay is not yet established. Add bounded blocker and completion traces to distinguish absent path, queue changes, synchronization and action boundary. No new movement eligibility restrictions or native hooks. Local build and runtime testing pending.

## 0.4.36-dev
User confirmed stationary crouch throws with both preplanned and newly drawn routes in 0.4.35-dev. Extend the existing first queued Run waypoint exception to a plain Crouch Toggle, resolved from the native eActionType enum. The current stance is preserved while throwing; the queued toggle remains native and takes precedence over synthetic sprint restoration once the throw completes. Synchronized, foreign, active and subsequent action boundaries are not exempted. If the enum is unavailable, retain the previous boundary policy. The direct-on-body Run UI interception is unchanged; this change targets separate queued stance waypoints. Regression cases cover both stances and guard conditions. Build and in-game native handoff validation pending; keep the temporary throw diagnostics for the next test.

## 0.4.37-dev
User confirmed the 0.4.36-dev queued stance-change scenarios work, following successful stationary and crouched movement tests in 0.4.35-dev. Remove temporary THROW-TRACE logging and its tracking state; retain the verified movement, blend, native queue handoff, and regression coverage. No behavior changes intended. Clean candidate awaits local build and smoke test before release.

## 0.4.38-dev

Temporary diagnostic for dk2-backlog #24. User confirmed the coordinated teammate's pie disappears immediately when Pause on Contact creates automatic wait/go-code markers, before resuming; teammate coordination is required for reproduction. Reuse the previously deployed exact-114-B PIE-TRACE create, edit, delete and path hooks with a 160-operation cap and look-action filtering, omitting the client notification hook. Add WAIT-TRACE request correlation (owner, code, index, location). No intentional gameplay changes. Remove tracing after diagnosis. Local Windows compilation and in-game validation pending.

## 0.4.39-dev

On 114-B, automatic Wait for Clear and coordination use independent native holds when there is an active pie. Preserve the existing pie entity and its target when the hold is created or reached. Manual go-codes on the active pie keep priority. Retain the waypoint traces for runtime validation.

## 0.4.40-dev

Add bounded 114-B diagnostics around automatic Wait for Clear completion. Record the wait timer, action queue, look lock, and body and aim directions on the server. No gameplay changes.

## 0.4.41-dev

Restore aim from the active pie as an automatic Wait for Clear completes on 114-B. Keep live combat targets and explicit aim locks in control. Preserve the native route and hold completion. Retain the facing traces for runtime validation.

## 0.4.42-dev

Begin returning aim to the active pie as the native Wait for Clear timer counts down. Use the native aim blend while the operator is still holding and retain the release-time handoff. Live target and explicit aim-lock checks still apply.

## 0.4.43-dev

Trace the full Wait for Clear countdown, including native aim commands, desired aim and the trooper’s current combat target. No gameplay changes.

## 0.4.44-dev

Keep the active pie’s settled aim during the automatic Wait for Clear countdown. Block the native travel-direction aim fallback while the pie owns the look lock and there is no live combat target. Keep the existing aim trace for validation.

## 0.4.45-dev

Trace facing and aim when automatically placed coordination holds activate and release. No gameplay changes.

## 0.4.46-dev

Preserve the active pie’s aim during automatic coordination holds after combat clears. Recover aim if combat changed it and prevent the travel-direction fallback once aim settles. Retain the coordination trace for runtime verification.

## 0.4.47-dev

Preserve pie aim through the release of an automatic coordination hold and its native synchronization action. Keep the movement and synchronization sequence in native code.

## 0.4.48-dev

Remove temporary pie lifecycle, automatic hold creation, and facing traces. In-game testing of 0.4.47-dev on 114-B confirmed that the non-spotter kept the active pie and its aim through automatic Alpha release and native synchronization.

## 0.4.48

- Automatic Wait for Clear and coordination preserve active pie points and keep troopers aimed through the automatic go-code release.
- Troopers can walk or crouch-walk along planned routes during stationary grenade throws. Queued Run and Crouch changes take effect after the throw.

## Rake5000 Gameplay Tweaks 0.4.56

On DK2 1.14-B, NPC Control preserves the native freed flag when a hostage is extracted so the game can count the rescue. Extracted hostages still lose command access. In-game testing confirmed extraction with an enemy alive using Follow, Run to Exit and a manually drawn route. The no-enemy map gives the expected immediate clear victory with hostage control enabled or disabled.

## Rake5000 Gameplay Tweaks 0.4.52

On 114-B, Alt+V clears active and queued Wait for Clear and Alpha through Delta holds generated by Gameplay Tweaks and cancels pending automatic placement. Manual waypoints, manually edited holds, movement paths, and pie points are preserved. The shortcut works paused or unpaused in missions. Shift+Alt+V clears only automatic go-codes, retaining Wait for Clear and manual holds. Rebind the shortcuts in Modloader or the in-mission Pause On Contact settings.

## Rake5000 Gameplay Tweaks 0.4.57-dev

Solid Characters experimental first candidate on exact 114-B: universal slow phasing, configurable friendly solid core (including player-controlled NPCs), and directional protection for engaging friendlies with independent retreat exceptions. The existing RadiusMeters setting is retained and quantized to 0.05 m. Slowdown scales the native AdvanceAlongPath distance budget once before waypoint advancement; hard contacts cancel the step. Older layouts retain legacy collision. Active living shoot targets are supported by the native player-brain target binding; area suppression and target-state transitions require in-game validation. See backlog #9. Not a release; gameplay validation pending.

## Rake5000 Gameplay Tweaks 0.4.58-dev

Solid Characters: reduce the default friendly solid core radius to 0.10 m following initial gameplay testing; keep 0.25 m slow phasing radius and 50% phasing speed. Rename the engagement protection option in both menus to "Prevent squeezing during engagement (except retreating)" and clarify its tooltip. Existing saved settings remain unchanged.

## Rake5000 Gameplay Tweaks 0.4.59-dev

Revise Modloader settings tooltips across all Gameplay Tweaks features. Explain gameplay effects and intentions, retain important exceptions and compatibility notes, and remove redundant implementation details, slider increments and base-key help. Separate legacy collision and reload tooltips where behavior differs by game build. No gameplay logic, saved settings or defaults changed.

## Rake5000 Gameplay Tweaks 0.4.60-dev

Shift+Alt+V clears automatically generated, unedited go-code holds while retaining Wait for Clear and manual holds. Alt+V remains the full automatic-hold clear. Both bindings are configurable in Modloader and in-mission settings. New contacts can still generate new holds; the shortcut does not disable automatic coordination.

## Rake5000 Gameplay Tweaks 0.4.61-dev

Remove explicit player-count/network-address exclusions and individual multiplayer tooltip warnings. Retain active-session, replay, ownership and local authoritative server requirements. Multiplayer compatibility remains untested.

## Rake5000 Gameplay Tweaks 0.4.62-dev

Fix the 1.13 HVT regression fixture exposed by multiplayer admission: a valid two-player path-entry bridge now reaches MakeControllable, whose StopActiveActivity callback had been cleared by the earlier isolated helper test. Supply the existing activity-cleanup fixture for that call and assert direct-order creation, exactly one cleanup, repeated-edit behavior, unchanged ownership, replay exclusion and Follow handoff. No gameplay changes; Alt+V and Shift+Alt+V remain unchanged. Multiplayer remains untested. Local build/test validation pending.

## Rake5000 Gameplay Tweaks 0.4.63-dev

Diagnostic-only candidate for the recurring #24 visible turn while an automatic Wait for Clear remains active. Restore the bounded 114-B WAIT-FACING trace from 0.4.47-dev, with additional first-three action queue IDs/types/codes/flags, recovery state, and native orientation pre/post samples. The production aim/hold logic is unchanged. Multiplayer remains untested. Remove temporary diagnostics after gameplay investigation.

## Rake5000 Gameplay Tweaks 0.4.64-dev

Fix the diagnostic-only WaitFacingWindow aggregate initializers: all four nonzero initializers now explicitly initialize last_orientation, avoiding missing-field-initializer errors under -Wall -Wextra -Werror. No gameplay changes. Local build validation pending.

## Rake5000 Gameplay Tweaks 0.4.65-dev

Solid Characters: calculate soft-phasing resistance from relative intended movement on 114-B, using the existing native distance-budget hook, verified Human_Server::IsMoving and m_moveSpeed, and read-only peer waypoint prediction. Close formations retain shared speed; only excess forward movement is scaled. Expand candidate reach by peer budget. Hard core, engagement protection, retreat, leader priority, saved settings and legacy layouts are unchanged. Invalid peer prediction retains the old stationary-peer slowdown. Sequential entity updates can produce transient differences when peers start, stop, turn or meet blockers; in-game and multiplayer validation pending. Ticket #9. Wait for Clear diagnostics unchanged.
