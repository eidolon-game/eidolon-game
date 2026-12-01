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

The manifest records playtest as `not run`. The current Studio Actions
workflow continues to invoke the default Arena mode.
