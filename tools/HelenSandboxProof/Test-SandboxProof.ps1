param([Parameter(Mandatory=$true)][string]$OutputRoot,
    [ValidateSet('Protocol','Launch','Bridge','Hostile','PreparedNetwork','All')][string]$Suite='Protocol',
    [ValidateSet('Win32','x64')][string]$WorkerPlatform='Win32',
    [ValidateSet('Win32','x64')][string]$SupervisorPlatform='Win32',
    [ValidateSet('None','CleanupHang')][string]$FixtureMode='None',
    [ValidateRange(1000,60000)][int]$FixtureTimeoutMilliseconds=60000)
$ErrorActionPreference='Stop'
. "$PSScriptRoot/Assert-ProofResult.ps1"
$repo=[IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..\..'))
$output=[IO.Path]::GetFullPath($OutputRoot)
if (-not $output.StartsWith(($repo+'\output\'),[StringComparison]::OrdinalIgnoreCase) -or (Test-Path -LiteralPath $output)) { throw 'Use a fresh directory under repository output.' }
if ($Suite -eq 'Protocol' -and ($WorkerPlatform -ne 'Win32' -or $SupervisorPlatform -ne 'Win32')) { throw 'Architecture comparison is not supported for Protocol.' }
New-Item -ItemType Directory -Path $output | Out-Null
if ($Suite -eq 'All') {
    $failed=$false
    $blocked=$false
    $reports=[Collections.Generic.List[object]]::new()
    foreach ($part in @('Protocol','Launch','Bridge','Hostile','PreparedNetwork')) {
        $partRoot=Join-Path $output $part
        $arguments=@('-NoProfile','-ExecutionPolicy','Bypass','-File',$PSCommandPath,'-OutputRoot',$partRoot,'-Suite',$part)
        if ($part -ne 'Protocol') { $arguments+=@('-WorkerPlatform',$WorkerPlatform,'-SupervisorPlatform',$SupervisorPlatform) }
        & powershell.exe @arguments
        $code=$LASTEXITCODE
        $resultPath=Join-Path $partRoot 'results.jsonl'
        if (Test-Path -LiteralPath $resultPath) {
            foreach ($line in [IO.File]::ReadAllLines($resultPath)) {
                if ([string]::IsNullOrWhiteSpace($line)) { continue }
                try {
                    $record=$line | ConvertFrom-Json -ErrorAction Stop
                    $reports.Add($record)
                } catch { $failed=$true }
            }
        } else { $failed=$true }
        try {
            $finalReport=Get-Content -LiteralPath (Join-Path $partRoot 'run.json') -Raw | ConvertFrom-Json -ErrorAction Stop
            if ((Get-ProofRunOutcome -Report $finalReport -ExitCode $code -ExpectedSuite $part) -ceq 'Blocked') { $blocked=$true }
        } catch { $failed=$true }
    }
    $outcome=if ($failed) { 'Fail' } elseif ($blocked) { 'Blocked' } else { 'Pass' }
    $report=[ordered]@{suite='All';outcome=$outcome;scope='Implemented native proof scenarios, not a security audit';results=$reports.ToArray()}
    $json=$report | ConvertTo-Json -Depth 8
    [IO.File]::WriteAllText((Join-Path $output 'summary.json'),$json)
    Write-Output $json
    if ($failed) { exit 1 }
    if ($blocked) { exit 2 }
    exit 0
}
$tool=Join-Path $repo 'games\HelenBatmanAA\scripts\Invoke-BatmanConsoleTool.ps1'
$savedPath=[Environment]::GetEnvironmentVariable('PATH','Process')
[Environment]::SetEnvironmentVariable('PATH',$null,'Process')
[Environment]::SetEnvironmentVariable('Path',$savedPath,'Process')
$project=if ($Suite -eq 'Protocol') { "$repo\tests\HelenSandboxProof.Tests\HelenSandboxProof.Tests.vcxproj" } else { "$PSScriptRoot\HelenSandboxSupervisor.vcxproj" }
$executable=if ($Suite -eq 'Protocol') { 'HelenSandboxProof.Tests.exe' } else { 'HelenSandboxSupervisor.exe' }
& $tool -FilePath 'C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\MSBuild.exe' -Arguments @(
    $project,'/t:Build','/p:Configuration=Release',"/p:Platform=$SupervisorPlatform","/p:ProofOutput=$output",'/m:1','/nodeReuse:false','/v:minimal')
$start=[Diagnostics.ProcessStartInfo]::new("$output\bin\$executable")
if ($Suite -ne 'Protocol') {
    & $tool -FilePath 'C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\MSBuild.exe' -Arguments @(
        "$PSScriptRoot\HelenSandboxWorker.vcxproj",'/t:Build','/p:Configuration=Release',"/p:Platform=$WorkerPlatform","/p:ProofOutput=$output",'/m:1','/nodeReuse:false','/v:minimal')
    $start.Arguments='"'+$output+'\bin\HelenSandboxWorker.exe"'
    if ($Suite -ne 'Launch') { $start.Arguments+=' '+$Suite }
    elseif ($FixtureMode -eq 'CleanupHang') { $start.Arguments+=' CleanupHang' }
}
$start.UseShellExecute=$false
if ($Suite -eq 'PreparedNetwork') {
    $preparedHash=(Get-FileHash -LiteralPath "$output\bin\HelenSandboxWorker.exe" -Algorithm SHA256).Hash
    $start.Arguments+=' '+$preparedHash
}
$artifacts=@(Get-ChildItem -LiteralPath "$output\bin" -Filter '*.exe' | ForEach-Object { [ordered]@{name=$_.Name;sha256=(Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256).Hash} })
[IO.File]::WriteAllText((Join-Path $output 'artifacts.json'),([ordered]@{suite=$Suite;workerPlatform=$WorkerPlatform;supervisorPlatform=$SupervisorPlatform;os=[Environment]::OSVersion.Version.ToString();artifacts=$artifacts} | ConvertTo-Json -Depth 5))
$workerAcl=if ($Suite -ne 'Protocol') { (Get-Acl -LiteralPath "$output\bin\HelenSandboxWorker.exe").Sddl } else { $null }
if ($workerAcl) { [IO.File]::WriteAllText((Join-Path $output 'original-worker-sddl.txt'),$workerAcl) }
$start.CreateNoWindow=$true
$start.RedirectStandardOutput=$true
$start.RedirectStandardError=$true
$process=[Diagnostics.Process]::new()
$process.StartInfo=$start
$recovery=$null
$failure=$null
$outcome='Fail'
if ($Suite -ne 'Protocol') {
    Add-Type -Path "$PSScriptRoot/FixtureRecoveryOwner.cs"
    $recovery=[FixtureRecoveryOwner]::new("$output\bin\HelenSandboxWorker.exe")
}
try {
    if (-not $process.Start()) { throw 'Fixture did not start.' }
    $stdout=$process.StandardOutput.ReadToEndAsync()
    $stderr=$process.StandardError.ReadToEndAsync()
    $timedOut=-not $process.WaitForExit($FixtureTimeoutMilliseconds)
    if ($timedOut) {
        $process.Kill()
        if (-not $process.WaitForExit(5000)) { throw 'Owned supervisor could not be joined after termination' }
    }
    if (-not [Threading.Tasks.Task]::WaitAll([Threading.Tasks.Task[]]@($stdout,$stderr),5000)) { throw 'Fixture output capture exceeded teardown deadline' }
    $result=$stdout.GetAwaiter().GetResult()
    $errors=$stderr.GetAwaiter().GetResult()
    [IO.File]::WriteAllText((Join-Path $output 'results.jsonl'),$result)
    [IO.File]::WriteAllText((Join-Path $output 'stderr.txt'),$errors)
    if ($timedOut) { throw 'Fixture exceeded outer deadline.' }
    if ($Suite -ne 'Protocol' -and (Get-Acl -LiteralPath "$output\bin\HelenSandboxWorker.exe").Sddl -cne $workerAcl) { throw 'Worker image ACL was not restored exactly' }
    foreach ($artifact in $artifacts) {
        if ((Get-FileHash -LiteralPath (Join-Path "$output\bin" $artifact.name) -Algorithm SHA256).Hash -cne $artifact.sha256) { throw 'Fixture executable changed during verification' }
    }
    Write-Output $result
    $outcome=Assert-ProofResult -ExitCode $process.ExitCode -OutputText $result -ErrorText $errors -ExpectedSuite $Suite -AllowBlocked
} catch {
    $failure=$_.ToString()
} finally {
    try {
        if ($recovery) {
            if ($process.Id -and -not $process.HasExited) { throw 'Recovery refused while supervisor is alive' }
            $recovery.Recover((Join-Path $output 'ownership.log'))
            if ((Get-Acl -LiteralPath "$output\bin\HelenSandboxWorker.exe").Sddl -cne $workerAcl) { throw 'External recovery did not restore exact image ACL' }
        }
        [IO.File]::WriteAllText((Join-Path $output 'cleanup.json'),'{"recovered":true}')
    } catch {
        $failure=([string]$failure)+"`nRECOVERY_FAILURE: "+$_.ToString()
        [IO.File]::WriteAllText((Join-Path $output 'cleanup.json'),'{"recovered":false}')
    } finally {
        if ($recovery) { $recovery.Dispose() }
        $process.Dispose()
    }
}
if ($failure) {
    [IO.File]::WriteAllText((Join-Path $output 'run.json'),([ordered]@{suite=$Suite;outcome='Fail';verified=$false} | ConvertTo-Json))
    [IO.File]::WriteAllText((Join-Path $output 'runner-error.txt'),$failure)
    throw $failure
}
[IO.File]::WriteAllText((Join-Path $output 'run.json'),([ordered]@{suite=$Suite;outcome=$outcome;verified=$true} | ConvertTo-Json))
if ($outcome -ceq 'Blocked') { exit 2 }
