param(
    [Parameter(Mandatory=$true)][string]$Pack,
    [Parameter(Mandatory=$true)][AllowEmptyString()][string[]]$Exports,
    [switch]$WrongCode
)
<# .SYNOPSIS Stages only a fresh fixture graphics recipe; runtime engine addresses are not invoked by this startup-only test. #>
$ErrorActionPreference='Stop'
$repository=[IO.Path]::GetFullPath((Join-Path $PSScriptRoot '../../..'))
$packPath=[IO.Path]::GetFullPath($Pack)
if (-not $packPath.StartsWith($repository+'\output\',[StringComparison]::OrdinalIgnoreCase)) { throw 'Graphics startup fixture requires repository-owned output.' }
$destination=Join-Path $packPath 'builds/retail/recipes/graphics.apply'
if (Test-Path -LiteralPath $destination) { throw 'Graphics recipe destination must be fresh.' }
$probe=@($Exports | Where-Object { $_ -match '^\s+\d+\s+[0-9A-F]+\s+([0-9A-F]{8})\s+_?HelenGraphicsRefreshProbe\s*$' })
if ($probe.Count -ne 1) { throw 'Require one fixture-owned refresh code export.' }
$null=$probe[0] -match '^\s+\d+\s+[0-9A-F]+\s+([0-9A-F]{8})\s+'
$rva=[Convert]::ToUInt32($Matches[1],16)
$source=Join-Path $repository 'games/HelenBatmanAA/scripts/live-graphics'
$recipe=Get-Content -LiteralPath "$source/graphics-recipe.json" -Raw | ConvertFrom-Json
New-Item -ItemType Directory -Path $destination | Out-Null
Copy-Item -LiteralPath "$source/graphics-recipe.json" -Destination "$destination/graphics-recipe.json"
foreach ($asset in $recipe.assets.PSObject.Properties.Value) {
    if ([IO.Path]::GetFileName($asset) -cne $asset) { throw 'Fixture expects flat declared graphics assets.' }
    Copy-Item -LiteralPath (Join-Path $source $asset) -Destination (Join-Path $destination $asset)
}
$fields=Get-Content -LiteralPath "$destination/config-fields.json" -Raw | ConvertFrom-Json
$fields.route='preferences'
[IO.File]::WriteAllText("$destination/config-fields.json",($fields | ConvertTo-Json -Depth 16))
$displacement=if ($WrongCode) { 7 } else { 6 }
$refresh=@{site=@{rva=$rva;expectedBytes=('85c00f840'+$displacement+'000000')};skipRva=($rva+8+$displacement);rebuildRva=($rva+8);deviceOffset=16;returnRvas=@($rva+8);frameOffsets=@(4,12)}
[IO.File]::WriteAllText("$destination/same-size-refresh.json",($refresh | ConvertTo-Json -Depth 16))
