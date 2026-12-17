<#
Verifies an extracted Win64 campaign package, not the Editor.
Levels, recorded separately in the report: extracted, launched, map_loaded, input_evidence, save_observed, resumed, played.
-Watch monitors a human session, then relaunches the package and asks the player whether chapter, position and
objective were restored. Without -Watch nothing here proves "saved", "resumed" or "played".
Only the game window is captured, never the desktop. Works in Windows PowerShell 5.1 and PowerShell 7.
Exit code 0 only when every level that was attempted passed.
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
if ($env:OS -ne 'Windows_NT') { throw 'Run this script on Windows.' }
if (Test-Path -LiteralPath $WorkDir) { throw "Use an empty work directory: $WorkDir" }

$report = [ordered]@{ zip = (Resolve-Path -LiteralPath $Zip).Path; zip_sha256 = (Get-FileHash -LiteralPath $Zip -Algorithm SHA256).Hash
    extracted = 'not run'; launched = 'not run'; map_loaded = 'not run'; input_evidence = 'not run'
    save_observed = 'not run'; resumed = 'not run'; played = 'not run (human only)'; notes = @() }
New-Item -ItemType Directory -Path $WorkDir -Force | Out-Null
$WorkDir = (Resolve-Path -LiteralPath $WorkDir).Path
$out = Join-Path $WorkDir 'report'
New-Item -ItemType Directory -Path $out -Force | Out-Null
function Save-Report { $report | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath (Join-Path $out 'packaged-test.json') -Encoding UTF8 }

# 1. extract and inspect
$pkg = Join-Path $WorkDir 'Windows'
Expand-Archive -LiteralPath $Zip -DestinationPath $pkg
$exe = Join-Path $pkg 'Eidolon.exe'; $bat = Join-Path $pkg 'Launch-Campaign-Prototype.bat'
$paks = @(Get-ChildItem -LiteralPath (Join-Path $pkg 'Eidolon/Content/Paks') -Filter *.pak -ErrorAction SilentlyContinue)
if (-not (Test-Path -LiteralPath $exe) -or -not (Test-Path -LiteralPath $bat) -or $paks.Count -eq 0) {
    $report.extracted = 'FAIL: missing Eidolon.exe, launcher or PAK'; Save-Report; exit 1
}
$report.extracted = 'pass'

# Development packages keep their saves inside the extracted folder. The per-user slot must stay untouched.
$log = Join-Path $pkg 'Eidolon/Saved/Logs/Eidolon.log'
$save = Join-Path $pkg 'Eidolon/Saved/SaveGames/EidolonAuthoredCampaign01.sav'
$userSave = Join-Path $env:LOCALAPPDATA 'Eidolon/Saved/SaveGames/EidolonAuthoredCampaign01.sav'
$runtimeDir = (Join-Path $pkg 'Eidolon\Binaries\Win64') + '\'
function Get-SaveHash([string]$Path) {
    if (Test-Path -LiteralPath $Path) { (Get-FileHash -LiteralPath $Path -Algorithm SHA256).Hash } else { '' }
}
$userSaveBefore = Get-SaveHash $userSave

Add-Type -AssemblyName System.Drawing
Add-Type @'
using System; using System.Runtime.InteropServices;
public static class EidWin {
  [StructLayout(LayoutKind.Sequential)] public struct RECT { public int L, T, R, B; }
  [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
  [DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
  [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h, out RECT r);
  [DllImport("user32.dll")] public static extern bool PrintWindow(IntPtr h, IntPtr dc, uint flags);
  [DllImport("user32.dll")] public static extern void keybd_event(byte vk, byte scan, uint flags, UIntPtr extra);
}
'@

function Start-PackagedGame {
    # Root Eidolon.exe is only a bootstrap: the game is the child process under Eidolon\Binaries\Win64.
    # Explorer never sets this variable; some automation shells do, and then the launcher cannot find Eidolon.exe.
    Remove-Item Env:NoDefaultCurrentDirectoryInExePath -ErrorAction SilentlyContinue
    Start-Process -FilePath $bat -WorkingDirectory $pkg -WindowStyle Minimized | Out-Null
    for ($i = 0; $i -lt 60; $i++) {
        Start-Sleep 2
        $found = Get-Process -Name 'Eidolon*' -ErrorAction SilentlyContinue |
            Where-Object { $_.Path -and $_.Path.StartsWith($runtimeDir, [StringComparison]::OrdinalIgnoreCase) } | Select-Object -First 1
        if ($found) { return $found }
    }
    return $null
}

function Wait-Campaign($Game) {
    $deadline = (Get-Date).AddSeconds($BootSeconds)
    while ((Get-Date) -lt $deadline) {
        $exited = $Game.HasExited
        if (Test-Path -LiteralPath $log) {
            $text = "$(Get-Content -LiteralPath $log -Raw -ErrorAction SilentlyContinue)"
            if ($text -match 'Fatal error|Unhandled Exception') { return 'FAIL: fatal error in log' }
            # The map name alone also appears in the logged command line, so require the completed load.
            if (-not $exited -and $text -match 'LogLoad: Took .+ LoadMap\(/Game/Eidolon/Maps/ValdrisPrologue') { return 'pass: ValdrisPrologue load completed' }
        }
        if ($exited) { return 'FAIL: the game exited before the map loaded' }
        Start-Sleep 3
    }
    return "FAIL: not loaded within $BootSeconds s"
}

function Save-WindowShot($Game, [string]$Name) {
    $Game.Refresh(); $handle = $Game.MainWindowHandle; $rect = New-Object EidWin+RECT
    if ($handle -eq [IntPtr]::Zero -or -not [EidWin]::GetWindowRect($handle, [ref]$rect)) { return $null }
    $width = $rect.R - $rect.L; $height = $rect.B - $rect.T
    if ($width -le 0 -or $height -le 0) { return $null }
    $bitmap = New-Object System.Drawing.Bitmap $width, $height
    $graphics = [System.Drawing.Graphics]::FromImage($bitmap)
    try {
        $dc = $graphics.GetHdc()
        try { $ok = [EidWin]::PrintWindow($handle, $dc, 2) } finally { $graphics.ReleaseHdc($dc) }
        if (-not $ok) { return $null }
        $path = Join-Path $out $Name; $bitmap.Save($path); return $path
    } finally { $graphics.Dispose(); $bitmap.Dispose() }
}

function Stop-PackagedGame($Game) {
    if ($Game.HasExited) { return }
    [void]$Game.CloseMainWindow()
    if (-not $Game.WaitForExit(15000)) { Stop-Process -Id $Game.Id -Force; [void]$Game.WaitForExit(5000) }
}

$game = $null
try {
    # 2. launch through the shipped launcher
    $game = Start-PackagedGame
    if (-not $game) { $report.launched = 'FAIL: no game process' }
    else {
        $report.launched = "pass: $($game.ProcessName) pid $($game.Id)"
        # 3. map loaded and no fatal error
        $report.map_loaded = Wait-Campaign $game
    }

    # 4. input evidence: hold W only while the game owns the keyboard, then compare its window
    if ($report.map_loaded -like 'pass*') {
        Start-Sleep 5; $game.Refresh(); [void][EidWin]::SetForegroundWindow($game.MainWindowHandle); Start-Sleep 1
        $before = Save-WindowShot $game 'before-input.png'
        if ($game.MainWindowHandle -eq [IntPtr]::Zero -or [EidWin]::GetForegroundWindow() -ne $game.MainWindowHandle) {
            $report.notes += 'Input step skipped: Windows did not give focus to the game window.'
        } else {
            [EidWin]::keybd_event(0x57, 0x11, 0, [UIntPtr]::Zero)
            try { Start-Sleep -Milliseconds 2500 } finally { [EidWin]::keybd_event(0x57, 0x11, 2, [UIntPtr]::Zero) }
            Start-Sleep 1; $after = Save-WindowShot $game 'after-input.png'
            $report.input_evidence = if (-not $before -or -not $after) { 'inconclusive: window capture unavailable' }
                elseif ((Get-FileHash -LiteralPath $before).Hash -eq (Get-FileHash -LiteralPath $after).Hash) { 'FAIL: frame unchanged after W' }
                else { 'frame changed after holding W (evidence only, check the two images)' }
        }
    }

    # 5. human session: checkpoint write, quit, relaunch, resume
    if ($Watch -and $report.map_loaded -like 'pass*') {
        Write-Host "Play now: complete an objective, reach a checkpoint, then quit the game (Alt+F4). Watching for $WatchMinutes min."
        $initial = Get-SaveHash $save; $end = (Get-Date).AddMinutes($WatchMinutes)
        while ((Get-Date) -lt $end -and -not $game.HasExited) { Start-Sleep 1 }
        $quit = $game.HasExited
        Stop-PackagedGame $game
        $saved = Get-SaveHash $save
        $report.save_observed = if ($saved -and $saved -ne $initial) { "pass: checkpoint $saved" } else { 'FAIL: no checkpoint written' }
        if (-not $quit) { $report.notes += 'The session reached the time limit and was closed by the script.' }
        if (Test-Path -LiteralPath $log) { Move-Item -LiteralPath $log -Destination (Join-Path $out 'session-1.log') }

        if ($report.save_observed -like 'pass*') {
            $game = Start-PackagedGame
            $reload = if ($game) { Wait-Campaign $game } else { 'FAIL: no game process' }
            if ($reload -notlike 'pass*') { $report.resumed = "FAIL on relaunch: $reload" }
            else {
                Start-Sleep 5; [void](Save-WindowShot $game 'after-resume.png')
                Write-Host 'The game was relaunched. Resume the checkpoint and look at chapter, position and objective.'
                $same = Read-Host 'Were chapter, position AND objective restored? (y/n)'
                $done = Read-Host 'Did you complete at least one objective in the first session? (y/n)'
                $report.resumed = if ($same -eq 'y') { 'pass: confirmed by the player' } else { 'FAIL: not confirmed by the player' }
                $report.played = if ($same -eq 'y' -and $done -eq 'y') { 'pass: objective, quit and resume confirmed by the player' } else { 'FAIL: not confirmed by the player' }
            }
        }
    }
} finally {
    if ($game) { Stop-PackagedGame $game }
    if ((Get-SaveHash $userSave) -ne $userSaveBefore) { $report.notes += 'FAIL: the per-user save slot changed, so the test was not isolated.' }
    Copy-Item -LiteralPath $log -Destination $out -ErrorAction SilentlyContinue
    Save-Report
}
Write-Host (Get-Content -LiteralPath (Join-Path $out 'packaged-test.json') -Raw)
if (@(@($report.Values) + @($report.notes) | Where-Object { "$_" -like 'FAIL*' }).Count) { exit 1 }
