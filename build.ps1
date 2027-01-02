[CmdletBinding()]
param([string]$Zig='zig',[switch]$RunTests)
$ErrorActionPreference='Stop'
$root=$PSScriptRoot
$build=Join-Path $root 'build'
New-Item -ItemType Directory -Force -Path $build | Out-Null
$env:ZIG_LOCAL_CACHE_DIR=Join-Path $root '.zig-cache'

function Invoke-Zig {
    param([string[]]$Arguments)
    & $Zig @Arguments
    if($LASTEXITCODE -ne 0){throw "Zig failed with exit code $LASTEXITCODE"}
}

$sources=@(
 'gameplay_tweaks/gameplay_tweaks.c','gameplay_tweaks/hvt.c','gameplay_tweaks/friendly_fire.c',
 'gameplay_tweaks/solid.c','gameplay_tweaks/reload.c','gameplay_tweaks/moving_throws.c',
 'gameplay_tweaks/suppression.c','gameplay_tweaks/contact.c','enemy_autopause/contact_115_bridge.s','hvt_control/gates_asm.s',
 'pie_targets/pie_targets.c','pie_targets/bridge.s',
 'gameplay_tweaks/waypoint_movement.c','gameplay_tweaks/equipment_movement.c',
 'suppression_moving_research/native_115_bridge.s'
) | ForEach-Object {Join-Path $root $_}
Invoke-Zig (@('cc','-shared','-target','x86_64-windows-gnu','-O2','-Wall','-Wextra','-Werror')+
 $sources+@('-o',(Join-Path $build 'Rake5000GameplayTweaks.dll'),'-luser32','-lwinmm','-lgdi32','-lcomctl32'))

function Invoke-SuiteTest {
    param([string]$Name,[string[]]$Sources,[string[]]$Libraries=@(),[switch]$AllowWarnings)
    $executable=Join-Path $build "$Name.exe"
    $paths=$Sources | ForEach-Object {Join-Path $root $_}
    $warnings=if(!$AllowWarnings){@('-Wall','-Wextra','-Werror')}else{@()}
    Invoke-Zig (@('cc','-target','x86_64-windows-gnu','-O0')+$warnings+$paths+@('-o',$executable)+$Libraries)
    & $executable
    if($LASTEXITCODE -ne 0){throw "$Name failed with exit code $LASTEXITCODE"}
}
if($RunTests){
    Invoke-SuiteTest 'test_solid_phasing' @('solid_characters/test_phasing.c')
    Invoke-SuiteTest 'test_crouched_waypoint' @('reload_walking_research/test_crouched_waypoint.c') @('-luser32')
    Invoke-SuiteTest 'test_contact_framing' @('enemy_autopause/test_contact_framing.c')
    Invoke-SuiteTest 'test_wait_placement' @('enemy_autopause/test_wait_placement.c')
    Invoke-SuiteTest 'test_wait_pie' @('enemy_autopause/test_wait_pie.c','enemy_autopause/contact_115_bridge.s')
    Invoke-SuiteTest 'test_contact_settings' @('enemy_autopause/test_contact_settings.c')
    Invoke-SuiteTest 'test_notice_position_115' @('enemy_autopause/test_notice_position_115.c')
    Invoke-SuiteTest 'test_suppression_startup' @('suppression_moving_research/test_startup.c','suppression_moving_research/test_highlight_bridge.s','suppression_moving_research/native_115_bridge.s','gameplay_tweaks/waypoint_movement.c')
    Invoke-SuiteTest 'test_pie_targets' @('pie_targets/test_pie_targets.c','pie_targets/bridge.s','pie_targets/test_bridge.s','pie_targets/native_predicate.s','gameplay_tweaks/waypoint_movement.c')
    Invoke-SuiteTest 'test_moving_throws' @('gameplay_tweaks/test_moving_throws.c',
        'gameplay_tweaks/waypoint_movement.c','gameplay_tweaks/equipment_movement.c') @('-luser32')
    Invoke-SuiteTest 'test_waypoint_movement' @('gameplay_tweaks/test_waypoint_movement.c','gameplay_tweaks/waypoint_movement.c')
    Invoke-SuiteTest 'test_equipment_movement' @('gameplay_tweaks/test_equipment_movement.c','gameplay_tweaks/waypoint_movement.c')
    Invoke-SuiteTest 'test_hvt' @('hvt_control/test_hvt.c','hvt_control/gates_asm.s','hvt_control/test_stubs.s',
        'hvt_control/native_owner_fixture.s','hvt_control/native_hold_fixture.s','hvt_control/native_path_capacity_fixture.s',
        'hvt_control/native_surrender_fixture.s','hvt_control/native_rescue_fixture.s') @('-luser32')
    Invoke-SuiteTest 'test_ffp' @('friendly_fire_prevention/tests/test_glue.c') -AllowWarnings
}

$settingsIcons=Join-Path $build 'package/textures/gui'
New-Item -ItemType Directory -Force -Path $settingsIcons | Out-Null
foreach ($state in 'normal','hover') {
    Copy-Item -LiteralPath (Join-Path $root "package/textures/gui/rgo_settings_$state.tga") -Destination $settingsIcons -Force
}
