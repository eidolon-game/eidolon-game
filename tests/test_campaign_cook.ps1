# PowerShell 7 smoke tests using disposable non-engine fixtures.
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
$check = Join-Path $PSScriptRoot '../scripts/build/Test-CampaignCook.ps1'
$root = Join-Path ([System.IO.Path]::GetTempPath()) ("eidolon cook " + [guid]::NewGuid())
$manifest = Join-Path $root 'input.json'
$plans = Join-Path $root 'Content/Eidolon/Data/Dungeons'
$maps = Join-Path $root 'Content/Eidolon/Maps'
$start = '/Game/Eidolon/Maps/ValdrisPrologue'
$one = '/Game/Eidolon/Maps/AbyssFloor001'
$two = '/Game/Eidolon/Maps/AbyssFloor002'

function Assert-CampaignFixture([string]$name, [string[]]$entries, [string]$expectedError = '') {
    @{ startup_map = $start; maps = $entries } | ConvertTo-Json | Set-Content -LiteralPath $manifest
    try {
        $result = & $check -ProjectRoot $root -ManifestPath $manifest
    } catch {
        if (!$expectedError -or !$_.Exception.Message.Contains($expectedError)) { throw }
        Write-Output "PASS $name"
        return
    }
    if ($expectedError -or $result.maps.Count -ne 3) { throw "Invalid result for $name" }
    Write-Output "PASS $name"
}

try {
    $null = New-Item -ItemType Directory -Path $plans, $maps
    foreach ($n in '001','002') { Set-Content (Join-Path $plans "abyss_${n}_authored.json") '{}' }
    foreach ($n in 'ValdrisPrologue','AbyssFloor001') { Set-Content (Join-Path $maps "$n.umap") 'fixture' }
    $full = @($start,$one,$two)
    Assert-CampaignFixture 'missing file' $full 'Missing or empty'
    $last = Join-Path $maps 'AbyssFloor002.umap'
    $null = New-Item -ItemType File -Path $last
    Assert-CampaignFixture 'empty file' $full 'Missing or empty'
    Set-Content $last 'fixture'
    Assert-CampaignFixture 'valid order' $full
    Assert-CampaignFixture 'startup only' @($start) 'every authored'
    Assert-CampaignFixture 'missing tutorial' @($start,$two) 'every authored'
    Assert-CampaignFixture 'reversed floors' @($start,$two,$one) 'position 1'
    Assert-CampaignFixture 'duplicate' @($start,$one,$one) 'position 2'
    Assert-CampaignFixture 'wrong map' @($start,'/Game/Other',$two) 'position 1'
    Rename-Item (Join-Path $plans 'abyss_002_authored.json') 'abyss_003_authored.json'
    Assert-CampaignFixture 'plan gap' $full 'Missing floor plan'
    Rename-Item (Join-Path $plans 'abyss_003_authored.json') 'abyss_002_authored.json'
    # 08's proposed 224-entry manifest is not a valid 21-floor preview.
    $extended = @($start) + @(1..100 | ForEach-Object { '/Game/Eidolon/Maps/AbyssFloor{0:000}' -f $_ }) +
        @(4..26 | ForEach-Object { '/Game/Eidolon/Maps/CampaignChapter{0:00}' -f $_ }) +
        @(1..100 | ForEach-Object { '/Game/Eidolon/Maps/FixtureStair{0:000}' -f $_ })
    if ($extended.Count -ne 224) { throw 'Wrong fixture size' }
    foreach ($floor in 3..21) {
        $n = $floor.ToString('000')
        Set-Content (Join-Path $plans "abyss_${n}_authored.json") '{}'
        Set-Content (Join-Path $maps "AbyssFloor$n.umap") 'fixture'
    }
    @{ startup_map = $start; maps = $extended[0..21] } | ConvertTo-Json | Set-Content -LiteralPath $manifest
    $preview = & $check -ProjectRoot $root -ManifestPath $manifest
    if ($preview.maps.Count -ne 22) { throw 'Wrong preview map count' }
    Write-Output 'PASS current 22-map preview'
    Assert-CampaignFixture 'extended manifest requires separate route support' $extended 'every authored'
} finally {
    if (Test-Path -LiteralPath $root) { Remove-Item -LiteralPath $root -Recurse -Force }
}
