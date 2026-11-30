# Gameplay Tweaks

Rake5000's native Door Kickers 2 Modloader suite for game builds 112 and 113. Current source: Gameplay Tweaks 0.2.47-dev.

Moving Suppression 0.8.0 preserves active suppression through native raising,
aiming and reload transitions. Startup uses native equip/priority commands to
make progress while preserving unrelated queued work. Explicit next-waypoint,
weapon-switch and toggle cancellation remain. State-change diagnostics explain
waiting and cancellation in dk2ml.log. The build includes startup regressions;
live startup behavior still needs user testing after deployment.

Installed 2026-11-25 through the suite deployment helper; component 0.8.0 is
included in Gameplay Tweaks 0.2.32-dev. Installed/staged/build DLL hashes match.
Startup and full suite regressions passed. Whole-suite offline initialization
now passes against 1.12 after Friendly Fire Prevention was updated to locate
the game image through the loader's symbols. Use dk2ml.log to confirm that the
game loaded the installed DLL.

## Build and test

On 64-bit Windows, install Zig or pass the path to an existing Zig executable. From a clean checkout run:

```powershell
./build.ps1 -Zig zig -RunTests
```

The build produces `build/Rake5000GameplayTweaks.dll`. Native instruction bridges and their test fixtures are checked in, so building and running the offline tests requires no game files. Test results do not replace in-game validation.

The local development workspace stages the DLL through `maintenance/deploy.ps1 -Module GameplayTweaks -Build`. The deployment build runs offline initialization against the target game before it stages the DLL.

## Game version 1.13 port

The 0.2.44-dev preview loads Solid Characters, Reload While Moving, Moving
Throws, Pause On Contact, Pie Targeting, Friendly Fire Prevention and Moving
Suppression on 1.13. NPC Control remains pending on 1.13. The full feature set
is available on 1.12.

The restored 1.13 PDB resolves `GameInput::ChangeSelection` and
`CouldHumanSeeHuman`. NPC Control now
captures the original AI behavior after `Human_Server::Init`, which exists
in both builds. The behavior fields used by the callback have the same
offsets in both builds. The regression fixture covers capturing saved
behavior without accepting an unrelated brain or saving `BeingControlled`
as the original behavior. The full suite initializes on 1.12.

NPC Control's command and selection patches still need porting. Several
client gates changed registers or moved into different functions. The old
control-grant routine is also inlined at multiple places in 1.13. Its
side effects include setting fog and control state, switching the NPC's
behavior and clearing its active activity.

`Human_Server::UpdateWaypointsMove` is inlined into
`Human_Server::Update` on 1.13. Solid Characters, Reload While Moving, and
Moving Throws register with a shared hook that brackets the inlined movement
block. It runs the callbacks around the original function on 1.12. The 1.13
bridge passed the offline install check and the nested state and register
tests. All three features also initialized together in an offline probe on
1.13. Reload uses the new `ImGui::Button` signature in that build. Moving
Throws uses the 1.13 animation layout and scopes its release callback to the
projectile creation call inside `Grenade::Update`. In-game verification
remains pending. In 0.2.40-dev the grenade action captures the queue created by
the inlined waypoint dispatcher and keeps weapon restoration from turning
into a fuse-timed waypoint stop after release.

Friendly Fire Prevention uses the new weapon-ready command and scopes idle
processing to the crouched-reload call in the inlined 1.13 idle branch. Version
0.2.42-dev rechecks an expired idle hold before raising and suppresses re-raising
inside an automatic shot already blocked by a friendly. Moving Suppression's
1.13 port replaces the inlined waypoint-facing and utility-menu blocks with
version- and instruction-guarded bridges, and scopes restart-on-edit to the
waypoint-change event in Net_ReceiveEvent. The original 1.12 hooks remain.
The gated source passed offline initialization with suppression active in
both game versions, plus startup, edit-event, menu policy and native bridge
execution regressions. Version 0.2.44-dev enables the module for in-game
validation. Live 0.2.44-dev testing showed native stationary suppression rather
than the managed command. 0.2.45-dev intercepts the additional inlined
DoAction dispatch inside waypoint collision before it sets STAND, and logs
113-only eligibility rejections. The user confirmed the four previously failing
suppression behaviors work in 0.2.45-dev. 0.2.46-dev refreshes active 113
suppression trajectory geometry from the current client actor position without
moving the waypoint or target, and separates global suppression intensity from
moving suppression controls. Distance and radius use 0.1 m steps; fire rate
uses integer limits 0-25 (0 unlimited). The user confirmed the visual correction,
settings and suppression behavior work in 0.2.46-dev. 0.2.47-dev changes the
fire-rate default to 5 rounds/sec; existing valid saved settings are preserved.
The 0.2.39-dev source added
Pie Targeting on 1.13.
Both its target check and its preview brightness patch passed an isolated
offline install check. While NPC Control is unavailable, the Pie Targeting
settings are in the Modloader manager. The 0.2.38-dev test installation
does not include these changes.

## Components

ControlHVTs, Friendly Fire Prevention, Solid Characters, Reload and Throw While Moving, Moving Suppression, Pause On Contact, and Pie Targeting. The QOL Tweaks menu can discover these modules through the existing settings interfaces.
