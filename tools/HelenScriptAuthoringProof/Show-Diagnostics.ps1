<##
@brief Builds trusted TypeScript demonstration fixtures and shows real supervisor-observed LPAC failures.
@details Requires the existing pinned engine checkout/compiler; creates only a fresh repository output tree.
It never installs a game mod. Native artifacts are rebuilt once or copied from a validated local receipt,
then reused unchanged while each generated TypeScript pack is compiled and run independently.
##>
param(
    [string]$OutputRoot,
    [string]$SourceRoot,
    [string]$BuildRoot,
    [string]$PreparedNativeRoot,
    [ValidateSet('Win32','x64')][string]$SupervisorPlatform='x64'
)
$ErrorActionPreference='Stop'
$repo=[IO.Path]::GetFullPath((Join-Path $PSScriptRoot '../..'))
if (-not $OutputRoot) { $OutputRoot=Join-Path $repo ('output\diagnostic-demo-'+[Guid]::NewGuid().ToString('N')) }
if (-not $SourceRoot) { $SourceRoot=Join-Path $repo 'output\quickjs-ng-v0.16.0-evaluation' }
$root=[IO.Path]::GetFullPath($OutputRoot)
if (-not $root.StartsWith($repo+'\output\',[StringComparison]::OrdinalIgnoreCase) -or (Test-Path -LiteralPath $root)) { throw 'Use a fresh repository output directory.' }
if ($PreparedNativeRoot -and $BuildRoot) { throw 'Choose either a build cache or prepared native artifacts.' }
$native=$PreparedNativeRoot
$observations=@()
foreach ($fixture in @('Valid','InitializationFailure','ReadyFailure','AfterReadFailure','WrongResult','HostileFailure')) {
    $pack=Join-Path $root ('packs\'+$fixture)
    & "$PSScriptRoot\Build-FixturePack.ps1" -OutputRoot $pack -Fixture $fixture | Out-Null
    $run=Join-Path $root ('runs\'+$fixture)
    $arguments=@{SourceRoot=$SourceRoot;OutputRoot=$run;Restricted=$true;PackRoot=$pack;SupervisorPlatform=$SupervisorPlatform}
    if ($native) { $arguments.PreparedNativeRoot=$native }
    elseif ($BuildRoot) { $arguments.BuildRoot=$BuildRoot }
    if ($fixture -cne 'Valid') { $arguments.ExpectScriptFailure=$true }
    & "$repo\tools\HelenScriptEngineEvaluation\Test-EngineEvaluation.ps1" @arguments | Out-Null
    $receipt=Get-Content -LiteralPath "$run\report.json" -Raw | ConvertFrom-Json
    if ($receipt.outcome -cne 'Pass') { throw 'Demonstration scenario did not verify.' }
    if (-not $native) { $native=$run }
    $nativeReceipt=Get-Content -LiteralPath "$native\report.json" -Raw | ConvertFrom-Json
    if ($receipt.sha256 -cne $nativeReceipt.sha256 -or $receipt.workerSha256 -cne $nativeReceipt.workerSha256) { throw 'Native binaries changed between script fixtures.' }
    if ($fixture -ceq 'Valid') {
        Write-Output 'SUCCESS: TypeScript ready handler read snapshot 42 inside LPAC.'
    } else {
        $diagnostic=$receipt.scriptDiagnostic
        $expectedPhase=if ($fixture -cin @('InitializationFailure','HostileFailure')) { 'initialization' } elseif ($fixture -ceq 'WrongResult') { 'validation' } else { 'ready-completion' }
        if ($diagnostic.phase -cne $expectedPhase) { throw "Wrong diagnostic phase for $fixture" }
        if ($fixture -ceq 'AfterReadFailure' -and $diagnostic.message -cne 'Snapshot was 42; the following TypeScript operation failed') { throw 'Post-read failure did not observe the actual capability value.' }
        if ($fixture -cne 'WrongResult' -and $diagnostic.stack -notmatch 'handler\.js:[1-9][0-9]*') { throw 'Delivered script failure lost its source location.' }
        # Render with JSON escaping again: never print decoded script control characters into the user's terminal.
        Write-Output ("EXPECTED FAILURE [$fixture]: "+($diagnostic | ConvertTo-Json -Depth 4 -Compress))
        $observations+=@{fixture=$fixture;diagnostic=$diagnostic;supervisorExit=$receipt.observedSupervisorExit}
    }
}
$summary=[ordered]@{outcome='Pass';scope='TypeScript fixture diagnostic delivery in LPAC, not game scripting approval';nativeArtifactsUnchanged=$true;observations=$observations}
[IO.File]::WriteAllText((Join-Path $root 'demo.json'),($summary | ConvertTo-Json -Depth 8),[Text.UTF8Encoding]::new($false))
Write-Output "Evidence: $root"
