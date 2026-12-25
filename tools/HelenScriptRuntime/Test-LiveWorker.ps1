param(
    [Parameter(Mandatory=$true)][string]$BuildRoot,
    [Parameter(Mandatory=$true)][string]$OutputRoot,
    [Parameter(Mandatory=$true)][string]$PolicyBundle,
    [ValidateSet('Valid','Throw','Loop','OutOfRange','BadInit','Mailbox','MailboxThrow','MailboxBadInit','Slot','SlotVerified','SlotCancel','SlotClose','SlotStale','Ini','IniCancel','IniStale','IniRouter','Persistent','PersistentCancel','PersistentSlotStale','PersistentFileStale','Graphics','OwnerFailure')][string]$Case='Valid',
    [switch]$RejectWorkerHash,
    [string]$GraphicsHostBuildRoot,
    [string]$WorkerImage,
    [string]$ExpectedWorkerSha256,
    [switch]$BatmanGraphics
)
<# .SYNOPSIS Stages a fresh live-worker fixture, runs actual LPAC exchanges, and verifies owned profile/ACL cleanup without touching Batman. #>
$ErrorActionPreference='Stop'
$repo=[IO.Path]::GetFullPath((Join-Path $PSScriptRoot '../..'))
$build=[IO.Path]::GetFullPath($BuildRoot)
$output=[IO.Path]::GetFullPath($OutputRoot)
$bundle=[IO.Path]::GetFullPath($PolicyBundle)
if (-not $output.StartsWith($repo+'\output\',[StringComparison]::OrdinalIgnoreCase) -or (Test-Path -LiteralPath $output)) {
    throw 'Use a fresh fixture directory beneath repository output.'
}
foreach ($inputPath in @($build,$bundle)) {
    if (-not $inputPath.StartsWith($repo+'\output\',[StringComparison]::OrdinalIgnoreCase) -or -not (Test-Path -LiteralPath $inputPath)) {
        throw 'Build and bundle must identify existing repository output inputs.'
    }
}
if ($RejectWorkerHash -and $Case -ne 'Valid') { throw 'Hash refusal must be tested separately from script failure.' }
if ([bool]$WorkerImage -ne [bool]$ExpectedWorkerSha256) {
    throw 'Explicit worker selection requires both WorkerImage and ExpectedWorkerSha256.'
}
$workerSource="$build/live/Release/HelenLiveWorker.exe"
if ($WorkerImage) {
    $workerSource=[IO.Path]::GetFullPath($WorkerImage)
    if (-not $workerSource.StartsWith($repo+'\output\',[StringComparison]::OrdinalIgnoreCase) -or
        -not (Test-Path -LiteralPath $workerSource -PathType Leaf)) {
        throw 'Explicit worker must identify an existing repository output file.'
    }
    if ($ExpectedWorkerSha256 -notmatch '^[0-9a-fA-F]{64}$') { throw 'Expected worker SHA-256 must contain exactly 64 hexadecimal characters.' }
    if ((Get-FileHash -LiteralPath $workerSource).Hash -ine $ExpectedWorkerSha256) {
        throw 'Explicit worker image does not match its expected SHA-256.'
    }
}
$graphicsHostName=if ($BatmanGraphics) { 'HelenBatmanGraphicsWorkerTests.exe' } else { 'HelenGraphicsWorkerDispatchTests.exe' }
if ($BatmanGraphics -and -not $GraphicsHostBuildRoot) { throw 'Batman native graphics requires an explicit graphics host build.' }
if ($GraphicsHostBuildRoot) {
    $graphicsBuild=[IO.Path]::GetFullPath($GraphicsHostBuildRoot)
    if (-not $graphicsBuild.StartsWith($repo+'\output\',[StringComparison]::OrdinalIgnoreCase) -or
        -not (Test-Path -LiteralPath "$graphicsBuild/Release/$graphicsHostName") -or
        $Case -ne 'Valid' -or $RejectWorkerHash) { throw 'Graphics execution requires a built repository fixture and the Valid case.' }
}
New-Item -ItemType Directory -Path "$output/bin" | Out-Null
$worker="$output/bin/HelenLiveWorker.exe"
$supervisor="$output/bin/HelenLiveWorkerIntegrationTests.exe"
$refreshBootstrapHash=$null
Copy-Item -LiteralPath $workerSource -Destination $worker
if ($WorkerImage -and (Get-FileHash -LiteralPath $worker).Hash -ine $ExpectedWorkerSha256) {
    throw 'Copied explicit worker does not match its expected SHA-256.'
}
if ($GraphicsHostBuildRoot) {
    Copy-Item -LiteralPath "$graphicsBuild/Release/$graphicsHostName" -Destination $supervisor
    if ($BatmanGraphics) {
        Copy-Item -LiteralPath "$graphicsBuild/Release/HelenGraphicsRefreshBootstrap.dll" -Destination "$output/bin/HelenGraphicsRefreshBootstrap.dll"
        $refreshBootstrapHash=(Get-FileHash -LiteralPath "$graphicsBuild/Release/HelenGraphicsRefreshBootstrap.dll").Hash
        if ((Get-FileHash -LiteralPath "$output/bin/HelenGraphicsRefreshBootstrap.dll").Hash -cne $refreshBootstrapHash) {
            throw 'Copied graphics refresh runtime differs from its selected build.'
        }
    }
} else {
    Copy-Item -LiteralPath "$build/live/Release/HelenLiveWorkerIntegrationTests.exe" -Destination $supervisor
}
Copy-Item -LiteralPath $bundle -Destination "$output/Policies.js"
. "$repo/tools/ConsoleProcessPolicy.ps1"
$previousMode=[HelenConsoleProcessPolicy]::SetErrorMode(0x8003)
Add-Type -Path "$repo/tools/HelenSandboxProof/FixtureRecoveryOwner.cs"
$originalAcl=(Get-Acl -LiteralPath $worker).Sddl
$workerHash=(Get-FileHash -LiteralPath $worker).Hash
$approved=if ($RejectWorkerHash) { '0'*64 } else { $workerHash }
$recovery=[FixtureRecoveryOwner]::new($worker)
$start=[Diagnostics.ProcessStartInfo]::new($supervisor)
$start.UseShellExecute=$false
$start.CreateNoWindow=$true
$start.RedirectStandardOutput=$true
$start.RedirectStandardError=$true
$start.Arguments='"'+$output+'\Policies.js" '+$approved+' '+$Case
if ($GraphicsHostBuildRoot) {
    $start.Arguments='"'+$repo+'\games\HelenBatmanAA\scripts\live-graphics"'
    $start.EnvironmentVariables['HELEN_GRAPHICS_FIXTURE_WORKER']=$worker
    $start.EnvironmentVariables['HELEN_GRAPHICS_FIXTURE_HASH']=$approved
    $start.EnvironmentVariables['HELEN_GRAPHICS_FIXTURE_SOURCE']="$output/Policies.js"
}
$process=[Diagnostics.Process]::new()
$process.StartInfo=$start
$started=$false
$failure=$null
$cleanup=$false
try {
    if (-not $process.Start()) { throw 'Live supervisor did not start.' }
    $started=$true
    $stdout=$process.StandardOutput.ReadToEndAsync()
    $stderr=$process.StandardError.ReadToEndAsync()
    if (-not $process.WaitForExit(20000)) { throw 'Live integration exceeded its outer deadline.' }
    if (-not [Threading.Tasks.Task]::WaitAll([Threading.Tasks.Task[]]@($stdout,$stderr),5000)) { throw 'Live output capture exceeded its deadline.' }
    [IO.File]::WriteAllText("$output/stdout.jsonl",$stdout.Result)
    [IO.File]::WriteAllText("$output/stderr.txt",$stderr.Result)
    if ($RejectWorkerHash) {
        if ($process.ExitCode -ne 1 -or $stdout.Result.Length -ne 0 -or
            $stderr.Result.Trim() -cne 'LIVE_INTEGRATION_FAILURE: Worker image does not match its approved SHA-256' -or
            (Test-Path -LiteralPath "$output/ownership.log")) { throw 'Expected worker hash refusal before any profile or worker creation.' }
    } else {
        if ($process.ExitCode -ne 0 -or $stderr.Result.Length -ne 0) { throw 'Live integration failed; inspect stderr.txt.' }
        if ($GraphicsHostBuildRoot) {
            $dispatchEvidence=if ($BatmanGraphics) { '(?m)^BATMAN_GRAPHICS_WORKER_NATIVE_PASS exchanges=25 fields=12\r?$' } else { '(?m)^GRAPHICS_WORKER_DISPATCH_PASS\r?$' }
            if (-not ($stdout.Result -match $dispatchEvidence) -or
                -not ($stdout.Result -match '(?m)^X86_RENDERER_BINDING_PASS\r?$')) { throw 'Missing successful graphics worker execution evidence.' }
        } else {
            $record=$stdout.Result | ConvertFrom-Json
            if ($record.suite -cne 'LiveWorkerIntegration' -or $record.outcome -cne 'Pass' -or $record.cleanup -ne $true) {
                throw 'Unexpected live integration evidence.'
            }
        }
    }
    if ((Get-Acl -LiteralPath $worker).Sddl -cne $originalAcl -or (Get-FileHash -LiteralPath $worker).Hash -cne $workerHash) {
        throw 'Native cleanup did not preserve exact worker bytes and ACL.'
    }
    if ($BatmanGraphics -and (Get-FileHash -LiteralPath "$output/bin/HelenGraphicsRefreshBootstrap.dll").Hash -cne $refreshBootstrapHash) {
        throw 'Graphics refresh runtime bytes changed during the fixture.'
    }
} catch { $failure=$_.ToString() }
finally {
    try {
        if ($started -and -not $process.HasExited) {
            $process.Kill()
            if (-not $process.WaitForExit(5000)) { throw 'Owned live supervisor remains alive.' }
        }
        $recovery.Recover("$output/ownership.log")
        if ((Get-Acl -LiteralPath $worker).Sddl -cne $originalAcl) { throw 'Recovered live worker ACL mismatch.' }
        $cleanup=$true
    } catch { $failure=([string]$failure)+"`nRECOVERY_FAILURE: "+$_.ToString() }
    finally {
        $recovery.Dispose()
        $process.Dispose()
        [void][HelenConsoleProcessPolicy]::SetErrorMode($previousMode)
    }
}
$report=[ordered]@{
    outcome=$(if ($failure) {'Fail'} else {'Pass'})
    case=$Case
    scope='Real prepared LPAC live exchanges and terminal lifecycle; no game mutation or installed pack changes'
    cleanup=$cleanup
    workerSha256=$workerHash
    workerSource=$workerSource
    explicitlySelectedWorker=[bool]$WorkerImage
    expectedWorkerSha256=$approved
    rejectedWorkerHash=[bool]$RejectWorkerHash
    graphicsWorkerDispatch=[bool]$GraphicsHostBuildRoot
    batmanGraphicsNative=[bool]$BatmanGraphics
    refreshBootstrapSha256=$refreshBootstrapHash
    supervisorSha256=(Get-FileHash -LiteralPath $supervisor).Hash
    policySha256=(Get-FileHash -LiteralPath "$output/Policies.js").Hash
    failure=$failure
}
$json=$report | ConvertTo-Json
[IO.File]::WriteAllText("$output/report.json",$json)
Write-Output $json
if ($failure) { throw $failure }
