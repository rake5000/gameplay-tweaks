# Gameplay Tweaks

Rake5000's native Door Kickers 2 Modloader suite for game build 112. Baseline: Gameplay Tweaks 0.2.30-dev.

## Build and test

On 64-bit Windows, install Zig or pass the path to an existing Zig executable. From a clean checkout run:

```powershell
./build.ps1 -Zig zig -RunTests
```

The build produces `build/Rake5000GameplayTweaks.dll`. Native instruction bridges and their test fixtures are checked in, so building and running the offline tests requires no game files. Test results do not replace in-game validation.

The local development workspace stages the DLL through `maintenance/deploy.ps1 -Module GameplayTweaks -Build`. The package folder, DLL name, activation entry, and settings retain their existing identities.

## Components

ControlHVTs, Friendly Fire Prevention, Solid Characters, Reload and Throw While Moving, Moving Suppression, Pause On Contact, and Pie Targeting. The QOL Tweaks menu can discover these modules through the existing settings interfaces.
