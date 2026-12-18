# Windows campaign prototype packaging

On a Windows x64 host with an authorized Unreal Engine 5.6 installation and
the required MSVC and Windows SDK, use PowerShell 7 from a fresh game checkout:

```powershell
pwsh -NoProfile -File scripts/Package-Windows.ps1 -EngineRoot "$env:UE_ROOT" -Campaign
```

The script builds the editor target, runs the authored map generators, verifies
the new `Saved/EidolonAuthoredMaps.json` manifest and every listed map package,
then passes those packages explicitly to Unreal Automation Tool for cooking.
Use a fresh checkout for retries after map generation. The script refuses
existing authored map packages, manifests and campaign prototype output so
earlier builds cannot supply stale files.

Keep the complete `Saved/DistributionCampaignPrototype/Windows` directory
together. Launch it with `Launch-Campaign-Prototype.bat` or add `-Launch` to
the packaging command. Both pass Valdris Prologue as the initial map and
`-EidolonAuthoredCampaign` to use the campaign prototype save slot.

Running the script without `-Campaign` uses the Arena build and its existing
`Saved/Distribution/Windows` output. The campaign prototype contains the
authored grayboxes listed in the manifest. Verify boot, traversal, save/load
and keyboard/controller play on the packaged build before recording a passed
runtime gate.

## Studio verification and delivery

The Studio wrapper also accepts `-Campaign` on an authorized Windows build
host. It checks the source commit, builds the editor and runs the Unreal
automation suite before packaging.

```powershell
pwsh -NoProfile -File scripts/build/Invoke-StudioWin64.ps1 -EngineRoot "$env:UE_ROOT" -Campaign
```

The wrapper checks the launcher command, finds the staged game executable and
cooked PAK files, and writes the following to `Saved/StudioWin64/delivery`.

- `Eidolon-Campaign-Prototype-Win64-<commit>.zip` with the complete staged Windows directory.
- `authored-maps.json` with the map list supplied to the cooker.
- `manifest.json` with the engine version, source commit, map, test count, archive and cook input hashes.

The manifest records playtest as `not run`. The manual Studio Actions
workflow defaults to Arena. Select campaign for this build. Dispatch requires registration on the default branch and the isolated integration/studio runner.

## Verify the cook inputs without an engine

Run `pwsh -NoProfile -File tests/test_campaign_cook.ps1` with PowerShell 7
from the game root. This checks the same read-only manifest validator used
before UAT and during delivery, using small disposable fixtures. It requires
Valdris and exactly one nonempty package per ordered plan under
`Content/Eidolon/Data/Dungeons/abyss_NNN_authored.json`, with no gaps.
Stage proposals outside this directory until the matching generator is ready.
The artifacts still require a real cook and a packaged playtest.
