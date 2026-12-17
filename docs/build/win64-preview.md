# Win64 campaign preview — build, delivery and verification

Owner: 19 Build (preview delivery). Branch: `build/win64-campaign-preview` from `studio/cloud-foundation` @ `863c0e14770bf5b4361c750bc9a2bda28c209f97` (contains all of `integration/studio` @ `82dc045`, 31 commits ahead, 0 behind).

## Entry points (verified in source on 2026-12-17)
- `scripts/build/Invoke-StudioWin64.ps1 -EngineRoot <UE_5.6> -Campaign` → compile, Unreal automation (must include `Eidolon.Campaign.Rules`), map generation, cook, package, ZIP + `manifest.json` in `Saved/StudioWin64/delivery`.
- `Launch-Campaign-Prototype.bat` is **generated** by `scripts/Package-Windows.ps1 -Campaign` inside the package (not tracked in Git): `Eidolon.exe /Game/Eidolon/Maps/ValdrisPrologue -EidolonAuthoredCampaign`, save slot `EidolonAuthoredCampaign01`.
- New: `scripts/build/Test-PackagedCampaign.ps1 -Zip <zip> [-Watch]` tests the **extracted** package (extracted / launched / map loaded / input evidence / checkpoint writes during a human session) and writes `packaged-test.json` + screenshots + log.
- New: `studio-win64.yml` input `campaign` (default true) runs the campaign wrapper and the packaged smoke test. The workflow must exist on the default branch to be dispatchable (GitHub rule): it is not registered today, so promoting it needs owner approval.

## Build host requirements
Windows 10/11 x64, UE **5.6** from the Epic Games Launcher (official), Visual Studio 2022 with *Game development with C++*, MSVC v143, Windows 10/11 SDK, PowerShell 7, Git + Git LFS, ~120 GB free (engine ~55 GB, project + DDC + package), 16 GB RAM minimum. GPU only needed for the visual playtest, not for compile/cook.

## Run on the build host
```powershell
git clone --branch build/win64-campaign-preview https://github.com/eidolon-game/eidolon-game D:\EidolonBuild\eidolon-game
cd D:\EidolonBuild\eidolon-game; git lfs pull
pwsh -NoProfile -File scripts/build/Invoke-StudioWin64.ps1 -EngineRoot "C:\Program Files\Epic Games\UE_5.6" -Campaign
pwsh -NoProfile -File scripts/build/Test-PackagedCampaign.ps1 -Zip (Get-Item Saved\StudioWin64\delivery\*.zip).FullName -Watch
```
Logs: `Saved/StudioWin64/diagnostics/{compile,automation,package}.log`, smoke report in `%TEMP%\EidolonPackagedTest\report`.

## Player instructions (to ship with the ZIP)
1. Extract the whole ZIP to a short path (e.g. `D:\Eidolon`). Keep all files together.
2. Double-click `Launch-Campaign-Prototype.bat` (starts in Valdris with the preview save slot).
3. If Windows asks, install the included prerequisites (`Engine\Extras\Redist\en-us\UEPrereqSetup_x64.exe`).

Controls: WASD / left stick move; mouse / right stick camera; Space / A jump; Shift / L3 sprint; left mouse / RB light attack; right mouse / RT heavy; Q / B dodge; F / LB block; E interact (prologue); R / Y restart.

## Status vocabulary (never merge them)
compiled → packaged → launched → played. Only the last needs a human (or the `-Watch` session) and must list what was done: objective, checkpoint, combat, return to Valdris, quit + resume.
