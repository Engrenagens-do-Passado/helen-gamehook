param([Parameter(Mandatory=$true)][string]$OutputRoot,
    [ValidateSet('Valid','InitializationFailure','ReadyFailure','AfterReadFailure','WrongResult','HostileFailure')][string]$Fixture='Valid')
$ErrorActionPreference='Stop'
$repo=[IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..\..'))
$output=[IO.Path]::GetFullPath($OutputRoot)
if (-not $output.StartsWith($repo+'\output\',[StringComparison]::OrdinalIgnoreCase) -or (Test-Path -LiteralPath $output)) { throw 'Use a fresh repository output directory.' }
$compiler=Join-Path $PSScriptRoot 'node_modules\typescript\lib\tsc.js'
$package=Get-Content -LiteralPath "$PSScriptRoot\node_modules\typescript\package.json" -Raw | ConvertFrom-Json
if ($package.version -cne '6.0.3') { throw 'The proof requires TypeScript 6.0.3; run the pinned local install.' }
$project=if ($Fixture -ceq 'Valid') { "$PSScriptRoot\tsconfig.json" } else { "$PSScriptRoot\fixtures\$Fixture\tsconfig.json" }
New-Item -ItemType Directory -Path $output | Out-Null
& "$repo\games\HelenBatmanAA\scripts\Invoke-BatmanConsoleTool.ps1" -FilePath (Get-Command node.exe -ErrorAction Stop).Source -Arguments @(
    $compiler,'--project',$project,'--outDir',$output,'--pretty','false')
$entry=Join-Path $output 'handler.js'
$emitted=@(Get-ChildItem -LiteralPath $output -File -Recurse)
if ($emitted.Count -ne 1 -or $emitted[0].FullName -cne $entry) { throw 'The proof requires exactly one emitted handler.js file.' }
$bytes=[IO.File]::ReadAllBytes($entry)
if ($bytes.Length -eq 0 -or $bytes.Length -gt 4088 -or $bytes -contains 0) { throw 'Generated source exceeds the proof envelope contract.' }
$utf8=[Text.UTF8Encoding]::new($false,$true)
[void]$utf8.GetString($bytes)
$manifest=[ordered]@{schema=1;api='helen.proof.v1';entry='handler.js';sha256=(Get-FileHash -LiteralPath $entry -Algorithm SHA256).Hash.ToLowerInvariant();compiler='typescript@6.0.3';capabilities=@('fixture.readSnapshot')}
[IO.File]::WriteAllText((Join-Path $output 'manifest.json'),($manifest | ConvertTo-Json -Depth 3 -Compress),$utf8)
Write-Output ([ordered]@{outcome='Pass';scope='TypeScript compilation only; script was not executed';manifest=(Join-Path $output 'manifest.json');sourceBytes=$bytes.Length} | ConvertTo-Json)
