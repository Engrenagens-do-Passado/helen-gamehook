param([Parameter(Mandatory=$true)][string]$SourceRoot,
    [Parameter(Mandatory=$true)][string]$OutputRoot,
    [switch]$Restricted,
    [ValidateSet('Valid','Invalid')][string]$SourceMode='Valid',
    [ValidateSet('Win32','x64')][string]$SupervisorPlatform='x64',
    [string]$BuildRoot,
    [string]$PackRoot,
    [string]$PreparedNativeRoot,
    [switch]$ExpectScriptFailure)
$ErrorActionPreference='Stop'
if ($SourceMode -eq 'Invalid' -and -not $Restricted) { throw 'Invalid-source fixture requires LPAC mode.' }
if ($SupervisorPlatform -eq 'Win32' -and -not $Restricted) { throw 'Win32 supervisor requires LPAC mode.' }
if ($PackRoot -and (-not $Restricted -or $SourceMode -ne 'Valid')) { throw 'Fixture packs require the valid LPAC source mode.' }
if ($ExpectScriptFailure -and (-not $Restricted -or -not $PackRoot -or $SourceMode -ne 'Valid')) { throw 'Expected script failures require a supplied LPAC fixture pack.' }
if ($PreparedNativeRoot -and (-not $Restricted -or $BuildRoot)) { throw 'Prepared native artifacts require LPAC mode and cannot be combined with a build cache.' }
$savedPath=[Environment]::GetEnvironmentVariable('PATH','Process')
[Environment]::SetEnvironmentVariable('PATH',$null,'Process')
[Environment]::SetEnvironmentVariable('Path',$savedPath,'Process')
$repo=[IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..\..'))
$source=[IO.Path]::GetFullPath($SourceRoot)
$output=[IO.Path]::GetFullPath($OutputRoot)
if (-not $output.StartsWith($repo+'\output\',[StringComparison]::OrdinalIgnoreCase) -or (Test-Path -LiteralPath $output)) { throw 'Use a fresh repository output directory.' }
$revision=& git -C $source rev-parse HEAD
if ($LASTEXITCODE -ne 0 -or $revision -cne '10b99693cdc3f37cdf05114bc2d5225de495c4a3') { throw 'Unexpected engine source revision.' }
$changes=& git -C $source status --porcelain --untracked-files=all
if ($LASTEXITCODE -ne 0 -or $changes) { throw 'Engine source must be an unmodified pinned checkout.' }
$pack=$null
if ($PackRoot) {
    . "$repo\tools\HelenScriptAuthoringProof\Read-ProofPack.ps1"
    $pack=Read-ProofPack $PackRoot
}
New-Item -ItemType Directory -Path $output | Out-Null
$build=Join-Path $output 'build'
if ($BuildRoot) {
    $build=[IO.Path]::GetFullPath($BuildRoot)
    if (-not $build.StartsWith($repo+'\output\',[StringComparison]::OrdinalIgnoreCase) -or -not (Test-Path -LiteralPath "$build\CMakeCache.txt")) { throw 'Incremental build must be an existing evaluation build under repository output.' }
}
$console=Join-Path $repo 'games\HelenBatmanAA\scripts\Invoke-BatmanConsoleTool.ps1'
$cmake='C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe'
$target=if ($Restricted) { 'HelenRestrictedEngineEvaluation' } else { 'HelenScriptEngineEvaluation' }
if ($PreparedNativeRoot) {
    $prepared=[IO.Path]::GetFullPath($PreparedNativeRoot)
    if (-not $prepared.StartsWith($repo+'\output\',[StringComparison]::OrdinalIgnoreCase)) { throw 'Prepared artifacts must be selected from repository output.' }
    $receipt=Get-Content -LiteralPath "$prepared\report.json" -Raw | ConvertFrom-Json
    if ($receipt.outcome -cne 'Pass' -or $receipt.revision -cne $revision -or $receipt.supervisorArchitecture -cne $SupervisorPlatform -or
        $receipt.sha256 -cne (Get-FileHash -LiteralPath "$prepared\build\Release\$target.exe").Hash -or
        $receipt.workerSha256 -cne (Get-FileHash -LiteralPath "$prepared\build\Release\HelenSandboxWorker.exe").Hash) { throw 'Prepared artifact identity or hashes do not match its successful receipt.' }
    New-Item -ItemType Directory -Path "$output\build\Release" | Out-Null
    Copy-Item -LiteralPath "$prepared\build\Release\$target.exe" -Destination "$output\build\Release\$target.exe"
    Copy-Item -LiteralPath "$prepared\build\Release\HelenSandboxWorker.exe" -Destination "$output\build\Release\HelenSandboxWorker.exe"
    if ((Get-FileHash -LiteralPath "$output\build\Release\$target.exe").Hash -cne $receipt.sha256 -or
        (Get-FileHash -LiteralPath "$output\build\Release\HelenSandboxWorker.exe").Hash -cne $receipt.workerSha256) { throw 'Copied prepared binaries changed identity.' }
} else {
& $console -FilePath $cmake -Arguments @('-S',$PSScriptRoot,'-B',$build,'-G','Visual Studio 18 2026','-A','x64',"-DQJS_SOURCE_ROOT=$source")
& $console -FilePath $cmake -Arguments @('--build',$build,'--config','Release','--target',$target,'--','/m:1','/nodeReuse:false','/v:minimal')
if ($BuildRoot) {
    New-Item -ItemType Directory -Path "$output\build\Release" | Out-Null
    Copy-Item -LiteralPath "$build\Release\$target.exe" -Destination "$output\build\Release\$target.exe"
    if ($Restricted) { Copy-Item -LiteralPath "$build\Release\HelenSandboxWorker.exe" -Destination "$output\build\Release\HelenSandboxWorker.exe" }
}
if ($Restricted -and $SupervisorPlatform -eq 'Win32') {
    & $console -FilePath 'C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\MSBuild.exe' -Arguments @(
        "$PSScriptRoot\HelenRestrictedEngineEvaluation.Win32.vcxproj",'/t:Build','/p:Configuration=Release','/p:Platform=Win32',"/p:ProofOutput=$output",'/m:1','/nodeReuse:false','/v:minimal')
}
}
$executable=Join-Path $output "build\Release\$target.exe"
$start=[Diagnostics.ProcessStartInfo]::new($executable)
$start.UseShellExecute=$false
$start.CreateNoWindow=$true
$start.RedirectStandardOutput=$true
$start.RedirectStandardError=$true
if ($SourceMode -eq 'Invalid') { $start.Arguments='--invalid-source' }
if ($pack) { $start.Arguments='--source-base64 '+$pack.SourceBase64 }
$process=[Diagnostics.Process]::new()
$process.StartInfo=$start
. "$repo\tools\ConsoleProcessPolicy.ps1"
$recovery=$null
$failure=$null
$started=$false
$worker=Join-Path $output 'build\Release\HelenSandboxWorker.exe'
if ($Restricted) {
    Add-Type -Path "$repo\tools\HelenSandboxProof\FixtureRecoveryOwner.cs"
    $originalAcl=(Get-Acl -LiteralPath $worker).Sddl
    $originalHash=(Get-FileHash -LiteralPath $worker -Algorithm SHA256).Hash
    [IO.File]::WriteAllText("$output\original-worker-sddl.txt",$originalAcl)
    $recovery=[FixtureRecoveryOwner]::new($worker)
}
$previousErrorMode=[HelenConsoleProcessPolicy]::SetErrorMode(0x8003)
try {
    if (-not $process.Start()) { throw 'Engine evaluation did not start.' }
    $started=$true
    $stdout=$process.StandardOutput.ReadToEndAsync()
    $stderr=$process.StandardError.ReadToEndAsync()
    $timedOut=-not $process.WaitForExit(15000)
    if ($timedOut) { $process.Kill(); if (-not $process.WaitForExit(5000)) { throw 'Evaluation failed to terminate.' } }
    if (-not [Threading.Tasks.Task]::WaitAll([Threading.Tasks.Task[]]@($stdout,$stderr),5000)) { throw 'Output capture deadline exceeded.' }
    [IO.File]::WriteAllText("$output\results.jsonl",$stdout.Result)
    [IO.File]::WriteAllText("$output\stderr.txt",$stderr.Result)
    $expected=@('modern','ambient','source-location','memory','stack','loop','ready-loop','native-deadline','ready-native-deadline','initialization-diagnostic','ready-diagnostic')
    if ($Restricted) { $expected=@('restricted-engine') }
    if ($SourceMode -eq 'Invalid') { $expected=@('source-rejection') }
    $lines=@($stdout.Result -split '\r?\n' | Where-Object { $_ })
    if ($ExpectScriptFailure) {
        $errorLines=@($stderr.Result -split '\r?\n' | Where-Object { $_ })
        if ($timedOut -or $process.ExitCode -ne 1 -or $lines.Count -ne 0 -or $errorLines.Count -ne 2) { throw 'Expected one diagnostic and independent nonzero script exit; inspect stderr.txt.' }
        $workerRecord=$errorLines[0] | ConvertFrom-Json
        if ($workerRecord.kind -cne 'worker-diagnostic' -or $workerRecord.trust -cne 'untrusted-worker-data' -or
            $workerRecord.text -isnot [string] -or $workerRecord.text.Length -gt 3500 -or
            $errorLines[1] -cne 'RESTRICTED_ENGINE_FAILURE: Restricted script failed: exit 1') { throw 'Missing authenticated terminal diagnostic or independent exit evidence.' }
        $scriptDiagnostic=$workerRecord.text | ConvertFrom-Json
        if ($scriptDiagnostic.schema -ne 1 -or $scriptDiagnostic.trust -cne 'untrusted-script-data' -or
            $scriptDiagnostic.kind -cnotin @('script-error','script-result-error')) { throw 'Unexpected fixture diagnostic content.' }
        $expected=@('script-failure')
    } else {
        if ($timedOut -or $process.ExitCode -ne 0 -or $stderr.Result -or $lines.Count -ne $expected.Count) { throw 'Engine evaluation failed; inspect results.jsonl and stderr.txt.' }
        for ($index=0; $index -lt $expected.Count; $index++) {
            $record=$lines[$index] | ConvertFrom-Json
            if ($record.case -cne $expected[$index] -or $record.outcome -cne 'Pass') { throw 'Unexpected fixture result.' }
        }
    }
    if ($Restricted -and ((Get-Acl -LiteralPath $worker).Sddl -cne $originalAcl -or (Get-FileHash -LiteralPath $worker -Algorithm SHA256).Hash -cne $originalHash)) { throw 'Native worker cleanup or image integrity failed.' }
} catch { $failure=$_.ToString() }
finally {
    try {
        if ($started -and -not $process.HasExited) {
            $process.Kill()
            if (-not $process.WaitForExit(5000)) { throw 'Owned evaluation supervisor remains alive.' }
        }
        if ($recovery) {
            $recovery.Recover("$output\build\ownership.log")
            if ((Get-Acl -LiteralPath $worker).Sddl -cne $originalAcl) { throw 'Recovered worker ACL mismatch.' }
        }
        [IO.File]::WriteAllText("$output\cleanup.json",'{"recovered":true}')
    } catch {
        $failure=([string]$failure)+"`nRECOVERY_FAILURE: "+$_.ToString()
        [IO.File]::WriteAllText("$output\cleanup.json",'{"recovered":false}')
    } finally {
        if ($recovery) { $recovery.Dispose() }
        $process.Dispose()
        [void][HelenConsoleProcessPolicy]::SetErrorMode($previousErrorMode)
    }
}
if ($failure) {
    [IO.File]::WriteAllText("$output\report.json",'{"outcome":"Fail"}')
    [IO.File]::WriteAllText("$output\runner-error.txt",$failure)
    throw $failure
}
$scope=if ($Restricted) { 'Trusted fixed engine fixtures in LPAC; not full sandbox acceptance' } else { 'Trusted engine literals outside LPAC; not sandbox acceptance' }
$report=[ordered]@{outcome='Pass';scope=$scope;revision=$revision;sha256=(Get-FileHash -LiteralPath $executable -Algorithm SHA256).Hash;os=[Environment]::OSVersion.Version.ToString();architecture='x64';cases=$expected}
if ($Restricted) { $report.workerSha256=$originalHash; $report.supervisorArchitecture=$SupervisorPlatform }
if ($pack) { $report.packSha256=$pack.Sha256; $report.nativeRebuilt=(-not [bool]$PreparedNativeRoot) }
if ($ExpectScriptFailure) { $report.scriptDiagnostic=$scriptDiagnostic; $report.expectedScriptFailure=$true; $report.observedSupervisorExit=1 }
$json=$report | ConvertTo-Json -Depth 4
[IO.File]::WriteAllText("$output\report.json",$json)
Write-Output $json
