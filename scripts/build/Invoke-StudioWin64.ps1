param(
    [Parameter(Mandatory = $true)][string]$EngineRoot,
    [switch]$Campaign,
    [switch]$CrawlerRig
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
if ($CrawlerRig -and -not $Campaign) { throw 'CrawlerRig requires Campaign.' }
if (-not $IsWindows) { throw 'Run this script in PowerShell 7 on Windows.' }

$root = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '../..')).Path
$project = Join-Path $root 'Eidolon.uproject'
$engine = (Resolve-Path -LiteralPath $EngineRoot).Path
$version = Get-Content -LiteralPath (Join-Path $engine 'Engine/Build/Build.version') -Raw | ConvertFrom-Json
if ($version.MajorVersion -ne 5 -or $version.MinorVersion -ne 6) {
    throw 'An authorized Unreal Engine 5.6 installation is required.'
}
$editor = Join-Path $engine 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
$requiredEngineFiles = @(
    $editor
    (Join-Path $engine 'Engine/Binaries/Win64/UnrealEditor.exe')
    (Join-Path $engine 'Engine/Build/BatchFiles/Build.bat')
    (Join-Path $engine 'Engine/Build/BatchFiles/RunUAT.bat')
)
foreach ($file in $requiredEngineFiles) {
    if (-not (Test-Path -LiteralPath $file -PathType Leaf)) { throw "Missing engine tool: $file" }
}

$commit = git -C $root rev-parse HEAD
if ($LASTEXITCODE -ne 0) { throw 'Unable to determine the source commit.' }
$status = git -C $root status --porcelain --untracked-files=all
if ($LASTEXITCODE -ne 0 -or $status) { throw 'Use a clean source checkout.' }
if ($env:GITHUB_SHA -and $env:GITHUB_SHA -ne $commit) {
    throw 'The checkout does not match the dispatched source commit.'
}

$evidence = Join-Path $root 'Saved/StudioWin64'
$distribution = if ($Campaign) {
    Join-Path $root 'Saved/DistributionCampaignPrototype'
} else {
    Join-Path $root 'Saved/Distribution'
}
$buildOutputs = @($evidence, $distribution, (Join-Path $root 'Binaries'), (Join-Path $root 'Intermediate'))
if ($Campaign) {
    $authoredManifestPath = Join-Path $root 'Saved/EidolonAuthoredMaps.json'
    $buildOutputs += $authoredManifestPath
}
foreach ($path in $buildOutputs) {
    if (Test-Path -LiteralPath $path) { throw "Use a fresh checkout. Existing build output: $path" }
}
if (-not $Campaign) {
    $arenaMap = Join-Path $root 'Content/Eidolon/Maps/Arena.umap'
    $arenaTracked = git -C $root ls-files -- 'Content/Eidolon/Maps/Arena.umap'
    if ($LASTEXITCODE -ne 0 -or ((Test-Path -LiteralPath $arenaMap) -and -not $arenaTracked)) {
        throw 'Unable to establish Arena provenance. Use a fresh checkout.'
    }
}
$diagnostics = Join-Path $evidence 'diagnostics'
New-Item -ItemType Directory -Path $diagnostics | Out-Null

& (Join-Path $root 'scripts/Build-Editor.ps1') -EngineRoot $engine 2>&1 |
    Tee-Object -FilePath (Join-Path $diagnostics 'compile.log')
$report = Join-Path $diagnostics 'automation'
$automationLog = Join-Path $diagnostics 'automation.log'
& $editor $project '-ExecCmds=Automation RunTests Eidolon' '-TestExit=Automation Test Queue Empty' `
    "-ReportExportPath=$report" "-abslog=$automationLog" -unattended -nop4 -nullrhi -nosplash -stdout -FullStdOutLogOutput
if ($LASTEXITCODE -ne 0) { throw 'Unreal Editor automation exited unsuccessfully.' }

$results = Get-Content -LiteralPath (Join-Path $report 'index.json') -Raw | ConvertFrom-Json
$tests = @($results.tests)
$campaignTests = @($tests | Where-Object { $_.fullTestPath -eq 'Eidolon.Campaign.Rules' })
if ($campaignTests.Count -ne 1 -or @($tests | Where-Object { $_.state -ne 'Success' }).Count -ne 0) {
    throw 'Automation must include Eidolon.Campaign.Rules and every reported test must succeed.'
}

$previousRig = $env:EIDOLON_CRAWLER_RIG
try {
    $env:EIDOLON_CRAWLER_RIG = if ($CrawlerRig) { '1' } else { '0' }
    & (Join-Path $root 'scripts/Package-Windows.ps1') -EngineRoot $engine -Campaign:$Campaign 2>&1 |
    Tee-Object -FilePath (Join-Path $diagnostics 'package.log')
} finally {
    $env:EIDOLON_CRAWLER_RIG = $previousRig
}
$windows = Join-Path $distribution 'Windows'
$executable = Get-Item -LiteralPath (Join-Path $windows 'Eidolon.exe')
if ($executable.PSIsContainer -or $executable.Length -lt 2) { throw 'The Win64 executable is missing or empty.' }
$binary = $executable.OpenRead()
try {
    if ($binary.ReadByte() -ne 0x4D -or $binary.ReadByte() -ne 0x5A) {
        throw 'The Win64 executable is missing the Windows executable signature.'
    }
} finally {
    $binary.Dispose()
}

$startupMap = '/Game/Eidolon/Maps/Arena'
$packageName = 'Arena'
if ($Campaign) {
    $packageName = 'Campaign-Prototype'
    $startupMap = '/Game/Eidolon/Maps/ValdrisPrologue'
    $null = & (Join-Path $PSScriptRoot 'Test-CampaignCook.ps1') -ProjectRoot $root -ManifestPath $authoredManifestPath
    $launcher = 'Launch-Campaign-Prototype.bat'
    $launchCommand = "Eidolon.exe $startupMap -EidolonAuthoredCampaign"
    if ($launchCommand -cnotin @(Get-Content -LiteralPath (Join-Path $windows $launcher) -Encoding ASCII)) {
        throw 'The packaged launcher must start the authored campaign in Valdris.'
    }
    $runtimePath = Join-Path $windows 'Eidolon/Binaries/Win64'
    $runtime = @(Get-ChildItem -LiteralPath $runtimePath -Filter 'Eidolon*.exe' -File -ErrorAction SilentlyContinue |
        Where-Object Length -gt 0)
    $pakPath = Join-Path $windows 'Eidolon/Content/Paks'
    $paks = @(Get-ChildItem -LiteralPath $pakPath -Filter '*.pak' -File -ErrorAction SilentlyContinue |
        Where-Object Length -gt 0)
    if ($runtime.Count -eq 0 -or $paks.Count -eq 0) {
        throw 'The campaign package is missing its runtime executable or cooked PAK content.'
    }
}

$delivery = Join-Path $evidence 'delivery'
New-Item -ItemType Directory -Path $delivery | Out-Null
$archiveName = "Eidolon-$packageName-Win64-$commit.zip"
$archive = Join-Path $delivery $archiveName
[System.IO.Compression.ZipFile]::CreateFromDirectory(
    $windows, $archive, [System.IO.Compression.CompressionLevel]::Optimal, $false
)
$manifest = [ordered]@{
    commit = $commit
    engine = $version
    platform = 'Win64'
    configuration = 'Development'
    map = $startupMap
    automationTestsPassed = $tests.Count
    archive = $archiveName
    sha256 = (Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash
    playtest = 'not run'
}
if ($Campaign) {
    $cookInput = Join-Path $delivery 'authored-maps.json'
    Copy-Item -LiteralPath $authoredManifestPath -Destination $cookInput
    $manifest['launcher'] = $launcher
    $manifest['crawler_rig_requested'] = [bool]$CrawlerRig
    if ($CrawlerRig) {
        $rigFile = Join-Path $root 'ContentSource/FirstDescentRig/SK_CrawlerStrike.glb'
        $manifest['crawler_glb_sha256'] = (Get-FileHash -LiteralPath $rigFile -Algorithm SHA256).Hash
    }
    $manifest['cook_input_manifest'] = 'authored-maps.json'
    $manifest['cook_input_sha256'] = (Get-FileHash -LiteralPath $cookInput -Algorithm SHA256).Hash
}
$manifest | ConvertTo-Json -Depth 8 | Set-Content -LiteralPath (Join-Path $delivery 'manifest.json') -Encoding UTF8
Write-Host "Built and packaged the Win64 Development $packageName at $commit. Playtest pending."
