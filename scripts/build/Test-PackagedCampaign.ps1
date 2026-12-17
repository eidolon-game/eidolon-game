<#
Verifies an extracted Win64 campaign package, not the Editor.
Levels, recorded separately in the report: extracted, launched, map-loaded, input-evidence, save-observed.
-Watch keeps monitoring while a human plays and records checkpoint writes (save slot changes).
Exit code 0 only when every level that was attempted passed. Nothing here proves "played" without -Watch and a human.
#>
param(
    [Parameter(Mandatory = $true)][string]$Zip,
    [string]$WorkDir = (Join-Path ([IO.Path]::GetTempPath()) 'EidolonPackagedTest'),
    [int]$BootSeconds = 240,
    [switch]$Watch,
    [int]$WatchMinutes = 30
)
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
if (-not $IsWindows) { throw 'Run this script in PowerShell 7 on Windows.' }

$report = [ordered]@{ zip = (Resolve-Path -LiteralPath $Zip).Path; zip_sha256 = (Get-FileHash -LiteralPath $Zip -Algorithm SHA256).Hash
    extracted = 'not run'; launched = 'not run'; map_loaded = 'not run'; input_evidence = 'not run'; save_observed = 'not run'; played = 'not run (human only)'; notes = @() }
$out = Join-Path $WorkDir 'report'
if (Test-Path -LiteralPath $WorkDir) { throw "Use an empty work directory: $WorkDir" }
New-Item -ItemType Directory -Path $out -Force | Out-Null
function Save-Report { $report | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath (Join-Path $out 'packaged-test.json') -Encoding UTF8 }

# 1. extract and inspect
$pkg = Join-Path $WorkDir 'Windows'
Expand-Archive -LiteralPath $Zip -DestinationPath $pkg
$exe = Join-Path $pkg 'Eidolon.exe'; $bat = Join-Path $pkg 'Launch-Campaign-Prototype.bat'
$paks = @(Get-ChildItem -LiteralPath (Join-Path $pkg 'Eidolon/Content/Paks') -Filter *.pak -ErrorAction SilentlyContinue)
if (-not (Test-Path $exe) -or -not (Test-Path $bat) -or $paks.Count -eq 0) { $report.extracted = 'FAIL: missing Eidolon.exe, launcher or PAK'; Save-Report; exit 1 }
$report.extracted = 'pass'

# 2. launch through the shipped launcher (windowed, own log)
$log = Join-Path $pkg 'Eidolon/Saved/Logs/Eidolon.log'
$save = Join-Path $pkg 'Eidolon/Saved/SaveGames/EidolonAuthoredCampaign01.sav'
$userSave = Join-Path $env:LOCALAPPDATA 'Eidolon/Saved/SaveGames/EidolonAuthoredCampaign01.sav'
$start = Get-Date
$proc = Start-Process -FilePath 'cmd.exe' -ArgumentList '/c', "`"$bat`"" -WorkingDirectory $pkg -PassThru -WindowStyle Normal
$game = $null
for ($i = 0; $i -lt 60 -and -not $game; $i++) { Start-Sleep 2; $game = Get-Process -Name 'Eidolon*' -ErrorAction SilentlyContinue | Where-Object { $_.StartTime -ge $start } | Select-Object -First 1 }
if (-not $game) { $report.launched = 'FAIL: no Eidolon process'; Save-Report; exit 1 }
$report.launched = "pass: $($game.ProcessName) pid $($game.Id)"

# 3. map loaded and no fatal error
$deadline = (Get-Date).AddSeconds($BootSeconds); $loaded = $false
while ((Get-Date) -lt $deadline -and -not $game.HasExited) {
    Start-Sleep 3
    if (Test-Path $log) {
        $text = Get-Content -LiteralPath $log -Raw -ErrorAction SilentlyContinue
        if ($text -match 'Fatal error|Unhandled Exception') { $report.map_loaded = 'FAIL: fatal error in log'; break }
        if ($text -match 'ValdrisPrologue' -and $text -match 'LogLoad: (Took|Game class)') { $loaded = $true; break }
    }
}
if ($loaded) { $report.map_loaded = 'pass: ValdrisPrologue in Eidolon.log' } elseif ($report.map_loaded -eq 'not run') { $report.map_loaded = "FAIL: not loaded within $BootSeconds s (exited=$($game.HasExited))" }

# 4. input evidence: focus window, hold W, compare screenshots (evidence only, not proof of gameplay)
Add-Type -AssemblyName System.Drawing, System.Windows.Forms
Add-Type @'
using System; using System.Runtime.InteropServices;
public static class EidIn {
  [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
  [DllImport("user32.dll")] public static extern void keybd_event(byte vk, byte scan, uint flags, UIntPtr extra);
}
'@
function Shot($name) { $b = [System.Windows.Forms.Screen]::PrimaryScreen.Bounds; $bmp = New-Object System.Drawing.Bitmap $b.Width, $b.Height
    $g = [System.Drawing.Graphics]::FromImage($bmp); $g.CopyFromScreen($b.Location, [System.Drawing.Point]::Empty, $b.Size); $p = Join-Path $out $name; $bmp.Save($p); $g.Dispose(); $bmp.Dispose(); $p }
if ($loaded -and -not $game.HasExited) {
    Start-Sleep 5; $game.Refresh(); [void][EidIn]::SetForegroundWindow($game.MainWindowHandle); Start-Sleep 1
    $a = Shot 'before-input.png'
    [EidIn]::keybd_event(0x57, 0x11, 0, [UIntPtr]::Zero); Start-Sleep -Milliseconds 2500; [EidIn]::keybd_event(0x57, 0x11, 2, [UIntPtr]::Zero)
    Start-Sleep 1; $b = Shot 'after-input.png'
    $same = (Get-FileHash $a).Hash -eq (Get-FileHash $b).Hash
    $report.input_evidence = if ($same) { 'FAIL: frame unchanged after W' } else { 'frame changed after holding W (evidence, verify screenshots)' }
}

# 5. watch a human session: checkpoint writes and clean shutdown
if ($Watch -and -not $game.HasExited) {
    Write-Host "Play now. Reach an objective, interact, take a checkpoint, quit and relaunch to resume. Watching for $WatchMinutes min."
    $writes = @(); $end = (Get-Date).AddMinutes($WatchMinutes)
    while ((Get-Date) -lt $end -and -not $game.HasExited) {
        foreach ($s in @($save, $userSave)) { if (Test-Path $s) { $t = (Get-Item $s).LastWriteTime; if ($t -gt $start -and ($writes -notcontains "$s|$t")) { $writes += "$s|$t" } } }
        Start-Sleep 2
    }
    $report.save_observed = if ($writes.Count) { "pass: $($writes.Count) checkpoint write(s)" } else { 'FAIL: no checkpoint written' }
    $report.notes += $writes
}
if (-not $game.HasExited) { Stop-Process -Id $game.Id }
Copy-Item -LiteralPath $log -Destination $out -ErrorAction SilentlyContinue
Save-Report
Write-Host (Get-Content (Join-Path $out 'packaged-test.json') -Raw)
if (@($report.Values | Where-Object { "$_" -like 'FAIL*' }).Count) { exit 1 }
