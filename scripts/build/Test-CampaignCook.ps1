# Read-only check shared by Package-Windows and the Studio delivery gate.
param(
    [Parameter(Mandatory = $true)][string]$ProjectRoot,
    [Parameter(Mandatory = $true)][string]$ManifestPath
)
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
$manifest = Get-Content -LiteralPath $ManifestPath -Raw -Encoding UTF8 | ConvertFrom-Json
$start = '/Game/Eidolon/Maps/ValdrisPrologue'
$plans = @(Get-ChildItem -LiteralPath (Join-Path $ProjectRoot 'Content/Eidolon/Data/Dungeons') -File |
    Where-Object { $_.Name -cmatch '^abyss_[0-9]{3}_authored\.json$' } | Sort-Object Name)
if ($plans.Count -lt 1 -or $plans.Count -gt 100 -or
    $manifest.startup_map -isnot [string] -or $manifest.startup_map -cne $start -or
    $manifest.maps -isnot [array] -or $manifest.maps.Count -ne ($plans.Count + 1)) {
    throw 'Campaign cook requires Valdris and every authored Abyss floor.'
}
for ($index = 0; $index -le $plans.Count; ++$index) {
    $expected = $start
    if ($index -gt 0) {
        $number = $index.ToString('000')
        if ($plans[$index-1].Name -cne "abyss_${number}_authored.json") {
            throw "Missing floor plan $number."
        }
        $expected = "/Game/Eidolon/Maps/AbyssFloor$number"
    }
    $entry = $manifest.maps[$index]
    if ($entry -isnot [string] -or $entry -cne $expected) {
        throw "Expected $expected at position $index."
    }
    $file = Join-Path $ProjectRoot ('Content/' + $expected.Substring('/Game/'.Length) + '.umap')
    if (!(Test-Path -LiteralPath $file -PathType Leaf) -or (Get-Item -LiteralPath $file).Length -eq 0) {
        throw "Missing or empty campaign map $expected."
    }
}
$manifest
