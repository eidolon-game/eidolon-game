# First Descent · city and tutorial staging

Generate fresh maps from a clean checkout using the campaign [Win64 instructions](windows-campaign-package.md). Existing maps are reused by design and are unsuitable for an A/B test. Record edited map hashes and never delete local maps to test a change. The previous local game revision is d4d3aa3631566d8ce981724e986187a8ca17010a.

The eight static GLBs share a verified import manifest. Hall at (105,475,0) with yaw −90 faces the square. Descent at (1450,−620,0) with yaw 180 faces west. Court is placed at the origin. Blocking shapes are hidden except for the backing of the Veyr facade. The exterior anchors retain their IDs, coordinates and ranges. Signs now rely on localized directions. Test both languages and check that the hall and the dormitory can be distinguished on a first visit. Compare the warm side light in the encounter with the cooler light visible beyond the grate. Watch for camera clipping on the approach to walls and in the gateway. Read the accompanying tools gallery in previews/first-descent/courtyard.

Run `python3 -B scripts/verify_portable.py` before packaging. Source checks cannot approve movement, occlusion, light levels or imported materials.

## Strike benchmark

Only in the staging revision, use a separate clean Win64 game clone and append `-Campaign -CrawlerRig` to scripts/build/Invoke-StudioWin64.ps1 after the engine path. Without the rig switch the static prototype remains the default. The launcher remains Launch-Campaign-Prototype.bat. Preserve both the GLB SHA and the package manifest. A requested rig is not proof of binding. Require the runtime log `EIDOLON Crawler rig bound` for each enemy, inspect collision with the debug overlay, and invalidate any static fallback or animation error. The root sphere, 140 cm horizontal default, 0.55 s preparation, 1.25 s recovery and native damage checks remain authoritative. The jaw midpoint lowered by 4.4 cm approximates the throat for camera instrumentation only. The rig has no walk cycle or root motion. Revalidate orientation, import, the sampler warning, recoil, contact and foot planting against real gameplay.

The optional importer requires one mesh, a 1.8 s clip and a shared skeleton. It never replaces an existing rig directory. The generator and post-import checks are in tools, previews/first-descent/strike. Offline tests include a damaged source, a missing tangent, missing weights, a removed joint, missing motion curves and a shifted time origin. API references for the editor and playback are [UE 5.6 animation sequences](https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/AnimSequence?application_version=5.6) and [skeletal components](https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/SkeletalMeshComponent?application_version=5.6).

## Input and evidence capture in the staged Development build

P / Menu toggles pause on the two opening maps. Tab / View cycles 100, 125 and 150 percent subtitles while paused. H / LT toggles temporary hiding of the prototype cube when its bounds obscure the threat. Settings are stored in the per-user presentation section of GameUserSettings.ini, outside campaign saves. Default off for the viewing aid. Test focus, held actions, controller reconnect and pause during a windup. The HUD uses a 5 percent safe inset and an opaque backing. The pause option is a prototype for the current placeholder, unsuitable as a final character treatment. Verify actual text widths, font, sRGB contrast and motion in packaged play. [UE 5.6 input actions](https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/InputAction?application_version=5.6).

First verify the included campaign launcher, then in the same extracted game directory use a separate test user. The following commands preserve its startup map and campaign switch. They do not alter a quest, force an encounter or bypass the save. Never overwrite a player's profile.

```powershell
./Eidolon.exe /Game/Eidolon/Maps/ValdrisPrologue -EidolonAuthoredCampaign -culture=it -EidolonVeyrReview -ResX=1920 -ResY=1080 -windowed -log
./Eidolon.exe /Game/Eidolon/Maps/ValdrisPrologue -EidolonAuthoredCampaign -culture=it -EidolonMeasure -EidolonShoulder=60 -EidolonCompareReach=140 -ResX=1920 -ResY=1080 -windowed -log
```

- With VeyrReview, F7 cycles establishing, threshold, bench, then normal camera. During chapter 1 and after committed reveal in chapter 3 only. Hold Kael at the same floor mark before both sets. Let exposure settle and capture a lossless native frame at each position, matching time, weather, light settings and resolution. The camera suppresses HUD but keeps controls live. Return to play with F7 before interacting. Capture actual gameplay separately. Preserve logs containing EIDOLON_VEYR. No animated humans are supplied for the performance review.
- With Measure, repeat the encounter at 140 and 190 cm enemy reach, each with 0, 60 and 100 cm lateral boom offset. Keep preparation, recovery and player reach fixed. Repeat without changing geometry and with the aid on. Use the same save, enemy, approach and camera angles. Capture the real shoulder position after spring arm collision. Offsets are requests, not measurements. Verify rig=1. Save logs and footage per case. To study an alternative interpretation repeat with the player sidestepping those distances, while keeping the shoulder fixed.
- EIDOLON_VIEW lines describe a projected landmark, an axis-aligned proxy bounds test, whether the aid hid the proxy, and a visibility trace ignoring the two actors. They cannot measure actual visible throat pixels. Viewpoint and bone pose can be from adjacent ticks. Inspect frames around the 0.55 s impact, compare to damage and audio and correlate with Unreal Insights. Re-run performance with measurement logging off. No overrides in Shipping.

In every run record hardware, driver, preset, resolution, language, flags and package SHA. Repeat in English. Preserve the raw captures and test the supplied launcher separately. Consult the staging handoff in docs for a full evidence checklist.

One full experimental matrix uses twelve separate logs at a single resolution. A half matrix evaluates the ordinary view. The other half enables the optional viewing aid before the tutorial. Save one run per file. EIDOLON_VIEW includes aid=0 or 1 even when the player proxy is outside the ray. Use tools/scripts/report_first_descent.py on the captures to check sample completeness and compute landmark counts. Do not infer final image quality from the counts.

## Campaign entry after the second day

Build this branch separately. Use the packaged Campaign launcher or start the editor with `-EidolonAuthoredCampaign` for Valdris. Starting the prologue directly without the flag blocks the entry. A wrong-mode save cannot replace the other slot on the Arena, Valdris or Abyss maps. On the second day, hear Riven on floor one, return and interact twice with the adventurer by the Guild. Verify that a failed save retains the warning and allows a retry. A successful checkpoint clears the warning and identifies floor 2. No change to schema 1.

Use the entrance to resume. Require the exact next numbered map. Test an unavailable map in a separate QA fixture and verify that neither the previous floor nor another level opens. Repair the fixture and retry the same save. On completing the quarry in this 21-floor preview, the stair returns to Valdris and the prompt ends the preview. Reload to check that no next-floor marker, grant or chapter transition occurred. This is a temporary route for the short build. The 08 campaign handoff requires its own exit and package list.

## QA 19/20 · isolated Development sessions

Apply only to Game revisions containing 2044485. Older ZIPs have different diagnostics. Use a dedicated test environment with no personal data and no existing test process. Run `Launch-Campaign-Prototype.bat` unchanged first. Confirm the actual map and movement in the game window, then quit normally. Use only capture of the game window if needed. Never capture the desktop. Do not run the external PR's screen probe.

In PowerShell 7 from the extracted Windows directory prepare a fresh test identity once per pair. This probe is available in Development with the campaign flag. A missing or invalid profile on a requested probe disables save IO. Ordinary launches still use their normal slots.

```powershell
$profileId = [guid]::NewGuid().ToString('N')
$qa = Join-Path $env:TEMP "EidolonQA-$profileId"
New-Item -ItemType Directory -Path $qa -ErrorAction Stop | Out-Null
$probeArgs = @('/Game/Eidolon/Maps/ValdrisPrologue','-EidolonAuthoredCampaign','-EidolonSmokeLog',"-EidolonSmokeProfile=$profileId")
Start-Process -FilePath .\Eidolon.exe -ArgumentList ($probeArgs + "-abslog=`"$qa\first.log`"") -Wait
```

Walk continuously for at least 1 m on the ground in Valdris. Complete the farewell and register at the Guild. Stop when the objective directs the player to the Abyss. Quit normally before entering it. Check that the game process ended. In the same shell start the second process with the same test identity.

```powershell
Start-Process -FilePath .\Eidolon.exe -ArgumentList ($probeArgs + "-abslog=`"$qa\second.log`"") -Wait
```

Confirm chapter 2, the Abyss entrance objective and the actual destination marker before doing anything else. Quit without movement or interaction. The new slot is EidolonQA_ followed by the profile digits. Keep it on the dedicated machine. Never copy personal saves, raw desktop images or unredacted logs. Use Tools `scripts/check_campaign_resume.py` with both local logs, the package and full Game SHA. The evidence index lists the supplied package hash and the declared revision. Reconcile them with the build manifest and observed process. PID reuse requires a fresh pair. A passing trace does not certify a human playtest, input device, visual quality or disk durability after power loss.

Keep the wider test separate. Use another isolated profile to follow chapter 2 cursors 0–6 and chapter 3 cursor 7. After the tutorial kills expect `EIDOLON_CHECKPOINT operation=written chapter=2 cursor=3 revision=0`. Verify gate, encounter, keyboard, controller, languages and recovery from a failed write. An invalid checkpoint may produce no receipt. Record all manual results, including failed attempts.
