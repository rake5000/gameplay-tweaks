# DK2 1.15 migration status - 0.5.11-dev

## Sprint reload stall investigation

The maintainer reproduced a planned reload stalling a sprinting trooper with a remaining path, even without Realistic Ammo Count, Pause on Contact or automatic Wait for Clear. Editing the path restored movement; toggling moving reloads did not. The 115-only `RWM-DIAG` trace uses existing reload, sprint and movement hooks, records distinct phase snapshots (max 128 lines per actor/reload), and resets on map load. No functional fix yet. Decision codes: 1 disabled/go-code, 2 eligibility/queue, 3 temporary crouch fallback, 4 reload not accepted, 5 moving reload accepted, 6 sprint reload accepted. Sprint detail 1 means blocked while reloading; movement-after detail 1 means sprint flags restored. UINT32_MAX denotes unavailable weapon/action/command. Remove temporary diagnostics after root cause is verified. Local validation pending.

## Notification centering

The 1.15 migration retained default ImGui placement because SetWindowPos was inlined. The maintainer confirmed the centering regression. The [verified native positioning research](https://github.com/rake5000/dk2-symbol-checks/blob/12e647ae35650a7ff33eaa32adcce86838d3b17d/handover/115/gameplay/notification-centering.md) establishes the NextWindowData offsets, HasPos/Always flags and center pivot behavior. The exact existing 115 identity gate enables the positioning request immediately before Begin; if another request is pending or frame/viewport data is invalid, the notice is skipped for that frame without consuming the request. Begin consumes the request, including when it returns false. The first auto-fit frame may defer placement. Older builds retain their original setter path. Added regression coverage for field isolation, viewport origin, pivot and rejected requests. Build, regressions and in-game validation pending.

## NPC path-drawing regression

Runtime diagnostics from 0.5.8-dev confirmed successful ownership, control, drag eligibility and StartPathEdit for civilians, HVTs and freed hostages, but zero main and branch path capacity. The 1.15 port incorrectly mapped the allocation predicate to the early controllability comparison at B60B4. Corrected to B6F10 (seven-byte CMP, resume B6F17) using the verified [path initialization research](https://github.com/rake5000/dk2-symbol-checks/blob/8dd9d26565ad4be24c03073bb5e39e97c4531735/handover/115/gameplay/npc-path-init.md). The bridge compares against immediate zero because R13D has already been restored. The original JNE, editor and game-state checks, both capacity stores (7400 and 1850), all native geometry calls and waypoint allocation are retained. The early control check is untouched. Temporary diagnostics removed. Added regression coverage for the exact gate and bridge register contract, disabled categories, native GoodGuys and transactional patch installation. The maintainer validated development candidate `1f20f95cf633a8c67dbf00b2ee4cba1aa8ceb32b` in-game: all six NPC movement, path editing, ordinary trooper movement and uncontrolled NPC permission checks passed. No separate regression results were reported.

Baseline: `8b6bcc57bcfb9a0c809237344027c22281f17ce3`.
Research: `78a6a0254010dd4c62761f8251c925eb8b65a8c9` in dk2-symbol-checks.
Follow-up research: `459a5a6`.
QOL reviewed: `0818d03a22c4fb925539590756027b0086a1ef57` (dev).

Version 0.5.9 promotes the validated NPC path fix without functional changes. The suite entry gate and manifest now admit the exact 115 profile. Settings IDs, initialization order, historical source profiles and installer readiness contract are preserved. No builds, CI, tests, native validation or deployment have been initiated.

| Component | Status |
| --- | --- |
| Shared movement | Separate PE and symbol identity, outlined movement hook with entry and caller guards. Fixtures cover identity and call mismatch and nested callback ordering. |
| Pause on Contact | Typed three-float rotation adapter; native 115 next-window positioning restores notification centering (local validation pending). Decorated array Combo remains the modern path. 115 independent holds, post-poll clearing, aim handoff and partial spotting have separate guarded bindings. |
| NPC Control | Candidate 115 profile: 25 mapped gates, four additional inline evacuation/rescue/death gates, bounded 32-row lookup with 0x168-byte stride, and nine safe hooks (including path editing and evacuation). Native initialization and the six NPC movement checks passed; other NPC checks not reported. |
| Solid Characters | Candidate 115 phasing profile with entry/call and field guards; old collision and optional peer-intent policies retained. |
| Reload While Moving | Candidate 115 hook RVAs, crouch queue binding with three native call guards and shared movement integration. |
| Moving Throws | Candidate 115 release, path/animation and trajectory bindings; release hook restricted to the Grenade::Update call return. |
| Moving Suppression | 115-specific candidate menu and inline collision bridges, relocated preview with six unwind ranges, event filter and MG exemption implemented using research 459a5a6. Native and in-game validation pending. |
| Friendly Fire Prevention | Candidate 115 outlined idle and human-owner ReadyAim path, one native radius operand, shared shooting hook and rollback preserved. Additional inlined ReadyAim callers still need review. |
| Pie Targeting | Candidate predicate and continuation guards; pointer-overload deletion shares the 115 NPC lifecycle rescue boundary, including when NPC Control starts disabled. |

## Consolidated local evidence pass (received in 459a5a6)

The follow-up evidence is available at dk2-symbol-checks handover/115/gameplay. The requests below are retained as the original migration scope; candidate bindings are implemented, with local validation pending.

Use the exact 115 executable/PDB pair. Export machine-readable instruction bytes, disassembly, function/inline parent names, RVAs, entry/exit register contracts and relative targets to the existing research repository. Do not build or run GT for this evidence pass.

1. NPC Control: map every entry in hvt_control/gates_114_b.h (25 patches and seven playable-human caller returns), plus all supplementary instruction windows in validate_114_b_bindings and gates_asm.s, to the equivalent 115 operation. Include full displaced instructions and continuation/skip targets, register/flag lifetimes, incoming branch targets, and whether a previous outlined gate is now inlined. Include 115 selection, roster/circle, constructor, default action, duplicate, closest target, wheel/menu, path-entry/path-done and direct-order owner gates; follow, arrest, VIP, rescue and count gates. Give exact table extent for AI::g_behaviors (10fc670), count 10f9b8c, verify 0x168-byte (360 decimal) definition and +8 hash. For inlined MakeControllable in CmdFollowToggle/ProcessCmdArrest, and CleanupForInactive in Die/RescueZone_Server::Update, identify safe equivalent pre-release points, type assignment and tally order. Preserve existing CmdEvacuate and StartPathEdit hooks. Include exact native waypoint deletion/path synchronization contracts.
2. Moving Suppression: export the entire 115 ActionWP_Client::UpdateSuppressionTrajectory function (all runtime-function ranges and chained unwind data), all RIP-relative and external branch relocation targets, and the 2.5/12.5 distance operand sites and float values. The existing generate_preview_code_114_b.py shows required format. Map every guard in suppression_moving_research/native_114_b.h, especially FillUtilityOptions menu block, locals/restores, skip/resume and epilogue, plus trigger/DoAction/collision sequence. Confirm 115 Net_ReceiveEvent 2bc390 event 0x15 branch and argument/scratch contract, shared wait-clear edits and MG category/hash binding.
3. Pause on Contact: export safe post-poll boundary at GameServer::Update 3044ea including incoming branches, displaced instructions, register/flag liveness and resume, specifically proving no overlap with QOL Speed Changer at 3044f5. Map all guards and return addresses in enemy_autopause/wait_pie_native.h, wait_aim_handoff.h and partial_spotter_native.h. Include correct DeleteActionWaypoint overloads and vtable slot/partial-visibility branch evidence.
4. Pie evacuation: map the pre-cleanup safe boundary in RescueZone_Server::Update and Die, including native owner/target association and tally order, without duplicate cleanup. Review FFP inlined ReadyAim parents ProcessCmdDoorShotgun and SniperPosition_Server::SerializeXMLRead for whether they bypass the human-owner protection. Confirm 115 grenade release argument setup and path replacement ordering against the existing Moving Throws contract.

## QOL coordination

115 GT pie predicate spans 144480..1444a1; QOL right-drag capture is downstream at 1444d7. Keep the two sites separate and preserve the accepted/rejected native join at 1444a8. QOL's proposed speed patch starts at 3044f5; GT must not overwrite those instructions or use an Update entry hook as a substitute for post-poll processing. Preserve settings interfaces, hotkey ownership, NPC settings and the native shared shoot/movement hooks. QOL dev was inspected but not modified.

## Installer and later local validation

Run the unified local installer to build, run regressions and verify offline initialization before any in-game validation. The 115 NPC profile retains nine safe hooks; two lifecycle gates install separately on the first frame and report their own status. The suite marker reports successful plugin initialization, not in-game validation.

Once the required migration is complete, test local updater initialization; pause/resume and centered contact/toggle/clear notifications (including first appearance, resolution changes and unaffected settings windows); adaptive camera with/without QOL; NPC selection, follow, arrest, evacuation, rescue count and path edit; phasing and engagement protection; reload/crouch restoration; stationary/moving/smart throws and path replacement; suppression preview/menu, waypoint edits and MG exception; FFP close-radius, line of fire, idle and shared suppression; pie targeting/right-drag/evacuation. Repeat representative checks on 114-B. These are future local test requirements, not results.
