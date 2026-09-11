<##
@brief Exercises host-owned failures where no valid worker diagnostic may be trusted or available.
@details Generates two fixed JavaScript fixtures under a fresh output tree, then requires real LPAC
rejection plus successful exact-resource recovery. Expected negative runs retain Fail receipts.
##>
param([Parameter(Mandatory=$true)][string]$OutputRoot,
    [Parameter(Mandatory=$true)][string]$SourceRoot,
    [Parameter(Mandatory=$true)][string]$PreparedNativeRoot,
    [ValidateSet('Win32','x64')][string]$SupervisorPlatform='x64')
$ErrorActionPreference='Stop'
$repo=[IO.Path]::GetFullPath((Join-Path $PSScriptRoot '../..'))
$root=[IO.Path]::GetFullPath($OutputRoot)
if (-not $root.StartsWith($repo+'\output\',[StringComparison]::OrdinalIgnoreCase) -or (Test-Path -LiteralPath $root)) { throw 'Use a fresh repository output directory.' }
$utf8=[Text.UTF8Encoding]::new($false)
foreach ($case in @(
    @{Name='UnobservedSuccess';Source='42;';Expected='Source success without the required snapshot exchange'},
    @{Name='NoTerminalReport';Source='while (true) {}';Expected='Pipe (deadline|cancellation pending)'}
)) {
    $pack=New-Item -ItemType Directory -Path (Join-Path $root ('packs\'+$case.Name))
    $sourceFile=Join-Path $pack.FullName 'handler.js'
    [IO.File]::WriteAllText($sourceFile,$case.Source,$utf8)
    $manifest=[ordered]@{schema=1;api='helen.proof.v1';entry='handler.js';sha256=(Get-FileHash -LiteralPath $sourceFile).Hash.ToLowerInvariant();compiler='typescript@6.0.3';capabilities=@('fixture.readSnapshot')}
    # The metadata is a development fixture declaration, not a claim that these literal negative probes were compiled.
    [IO.File]::WriteAllText((Join-Path $pack.FullName 'manifest.json'),($manifest | ConvertTo-Json -Compress),$utf8)
    $run=Join-Path $root ('runs\'+$case.Name)
    $rejected=$false
    try {
        & "$PSScriptRoot\Test-EngineEvaluation.ps1" -SourceRoot $SourceRoot -OutputRoot $run -PreparedNativeRoot $PreparedNativeRoot -Restricted -PackRoot $pack.FullName -SupervisorPlatform $SupervisorPlatform | Out-Null
    } catch { $rejected=$true }
    $receipt=Get-Content -LiteralPath "$run\report.json" -Raw | ConvertFrom-Json
    $cleanup=Get-Content -LiteralPath "$run\cleanup.json" -Raw | ConvertFrom-Json
    $stderr=Get-Content -LiteralPath "$run\stderr.txt" -Raw
    if (-not $rejected -or $receipt.outcome -cne 'Fail' -or $cleanup.recovered -ne $true -or
        $stderr -notmatch $case.Expected -or $stderr -match 'worker-diagnostic' -or
        (Get-Content -LiteralPath "$run\results.jsonl" -Raw)) { throw "Host refusal was not verified: $($case.Name)" }
    Write-Output ("HOST REFUSAL VERIFIED: "+$case.Name)
}
Write-Output '{"suite":"TerminalRefusals","outcome":"Pass"}'
