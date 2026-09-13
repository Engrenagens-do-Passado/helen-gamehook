param(
    [Parameter(Mandatory=$true)][string]$BuildRoot,
    [Parameter(Mandatory=$true)][string]$OutputRoot,
    [Parameter(Mandatory=$true)][string]$HandlerPath,
    [switch]$RejectWorkerHash,
    [ValidateSet('Valid','WrongType','Nonfinite','OutOfRange','Throw','Loop')][string]$Case='Valid'
)
$ErrorActionPreference='Stop'
$repo=[IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..\..'))
$build=[IO.Path]::GetFullPath($BuildRoot)
$output=[IO.Path]::GetFullPath($OutputRoot)
$handler=[IO.Path]::GetFullPath($HandlerPath)
if ($RejectWorkerHash -and $Case -ne 'Valid') { throw 'Worker approval refusal must be tested separately from script failures.' }
if (-not $output.StartsWith($repo+'\output\',[StringComparison]::OrdinalIgnoreCase) -or (Test-Path -LiteralPath $output)) {
    throw 'Use a fresh output directory beneath this repository.'
}
if (-not $build.StartsWith($repo+'\output\',[StringComparison]::OrdinalIgnoreCase) -or -not (Test-Path -LiteralPath "$build\CMakeCache.txt")) {
    throw 'BuildRoot must identify an existing repository output build.'
}
if (-not $handler.StartsWith($repo+'\output\',[StringComparison]::OrdinalIgnoreCase) -or -not (Test-Path -LiteralPath $handler -PathType Leaf)) {
    throw 'Use a compiled handler beneath repository output.'
}
New-Item -ItemType Directory -Path "$output\bin" | Out-Null
$worker="$output\bin\HelenSandboxWorker.exe"
$supervisor="$output\bin\HelenScalarSessionIntegrationTests.exe"
Copy-Item -LiteralPath "$build\scalar\Release\HelenSandboxWorker.exe" -Destination $worker
Copy-Item -LiteralPath "$build\scalar\Release\HelenScalarSessionIntegrationTests.exe" -Destination $supervisor
Copy-Item -LiteralPath $handler -Destination "$output\handler.js"
$expectedRejection=$null
$fixtureSource=$null
switch ($Case) {
    'WrongType' { $fixtureSource="helen.onReady(() => '4');"; $expectedRejection='finite primitive number' }
    'Nonfinite' { $fixtureSource='helen.onReady(() => NaN);'; $expectedRejection='finite primitive number' }
    'OutOfRange' { $fixtureSource='helen.onReady(() => 9);'; $expectedRejection='outside its approved finite bounds' }
    'Throw' { $fixtureSource="helen.onReady(() => { throw Error('startup rejection fixture'); });"; $expectedRejection='startup rejection fixture' }
    'Loop' { $fixtureSource='helen.onReady(() => { while(true) {} });'; $expectedRejection='interrupted' }
}
if ($fixtureSource) { [IO.File]::WriteAllText("$output\handler.js",$fixtureSource) }
. "$repo\tools\ConsoleProcessPolicy.ps1"
Add-Type -Path "$repo\tools\HelenSandboxProof\FixtureRecoveryOwner.cs"
$originalAcl=(Get-Acl -LiteralPath $worker).Sddl
$workerHash=(Get-FileHash -LiteralPath $worker).Hash
$recovery=[FixtureRecoveryOwner]::new($worker)
$start=[Diagnostics.ProcessStartInfo]::new($supervisor)
$start.UseShellExecute=$false
$start.CreateNoWindow=$true
$start.RedirectStandardOutput=$true
$start.RedirectStandardError=$true
$approvedHash=if ($RejectWorkerHash) { '0'*64 } else { $workerHash }
$start.Arguments='"'+$output+'\handler.js" '+$approvedHash
if ($expectedRejection) { $start.Arguments+=' "'+$expectedRejection+'"' }
$process=[Diagnostics.Process]::new()
$process.StartInfo=$start
$previousErrorMode=[HelenConsoleProcessPolicy]::SetErrorMode(0x8003)
$failure=$null
$started=$false
$cleanup=$false
try {
    if (-not $process.Start()) { throw 'Scalar integration supervisor did not start.' }
    $started=$true
    $stdout=$process.StandardOutput.ReadToEndAsync()
    $stderr=$process.StandardError.ReadToEndAsync()
    if (-not $process.WaitForExit(15000)) { throw 'Scalar integration exceeded its outer timeout.' }
    if (-not [Threading.Tasks.Task]::WaitAll([Threading.Tasks.Task[]]@($stdout,$stderr),5000)) { throw 'Output capture exceeded its deadline.' }
    [IO.File]::WriteAllText("$output\stdout.jsonl",$stdout.Result)
    [IO.File]::WriteAllText("$output\stderr.txt",$stderr.Result)
    if ($RejectWorkerHash) {
        if ($process.ExitCode -ne 1 -or $stdout.Result.Length -ne 0 -or
            $stderr.Result.Trim() -cne 'SCALAR_INTEGRATION_FAILURE: Worker image does not match its approved SHA-256' -or
            (Test-Path -LiteralPath "$output\ownership.log")) {
            throw 'Expected worker hash rejection before profile creation or process launch.'
        }
    } else {
        if ($process.ExitCode -ne 0 -or $stderr.Result.Length -ne 0) { throw 'Scalar integration failed; inspect stderr.txt.' }
        $record=$stdout.Result | ConvertFrom-Json
        if ($expectedRejection) {
            if ($record.suite -cne 'ScalarSessionRejection' -or $record.outcome -cne 'Pass' -or $record.slotsUnchanged -ne $true) {
                throw 'Expected script refusal preserving both real native slots.'
            }
        } elseif ($record.suite -cne 'ScalarSessionIntegration' -or $record.outcome -cne 'Pass' -or $record.input -ne 3 -or $record.subtitleScale -ne 4) {
            throw 'Unexpected scalar integration evidence.'
        }
    }
    if ((Get-Acl -LiteralPath $worker).Sddl -cne $originalAcl -or (Get-FileHash -LiteralPath $worker).Hash -cne $workerHash) {
        throw 'Native cleanup did not restore the worker image exactly.'
    }
} catch { $failure=$_.ToString() }
finally {
    try {
        if ($started -and -not $process.HasExited) {
            $process.Kill()
            if (-not $process.WaitForExit(5000)) { throw 'Owned scalar supervisor remains alive.' }
        }
        $recovery.Recover("$output\ownership.log")
        if ((Get-Acl -LiteralPath $worker).Sddl -cne $originalAcl) { throw 'Recovery ACL mismatch.' }
        $cleanup=$true
    } catch { $failure=([string]$failure)+"`nRECOVERY_FAILURE: "+$_.ToString() }
    finally {
        $recovery.Dispose()
        $process.Dispose()
        [void][HelenConsoleProcessPolicy]::SetErrorMode($previousErrorMode)
    }
}
$report=[ordered]@{
    outcome=$(if ($failure) {'Fail'} else {'Pass'})
    case=$Case
    scope='Compiled Batman handler in LPAC to real native slot storage; not game startup integration or worker publisher approval'
    cleanup=$cleanup
    workerSha256=$workerHash
    expectedWorkerSha256=$approvedHash
    expectedWorkerHashRejection=[bool]$RejectWorkerHash
    supervisorSha256=(Get-FileHash -LiteralPath $supervisor).Hash
    handlerSha256=(Get-FileHash -LiteralPath "$output\handler.js").Hash
    failure=$failure
}
$json=$report | ConvertTo-Json
[IO.File]::WriteAllText("$output\report.json",$json)
Write-Output $json
if ($failure) { throw $failure }
