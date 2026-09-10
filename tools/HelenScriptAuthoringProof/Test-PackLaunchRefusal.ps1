param([Parameter(Mandatory=$true)][string]$OutputRoot,
    [Parameter(Mandatory=$true)][string]$SourceRoot,
    [Parameter(Mandatory=$true)][string]$PreparedNativeRoot)
$ErrorActionPreference='Stop'
$repo=[IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..\..'))
& "$PSScriptRoot\Build-FixturePack.ps1" -OutputRoot "$OutputRoot\pack"
$entry=Join-Path $OutputRoot 'pack\handler.js'
$bytes=[IO.File]::ReadAllBytes($entry)
$bytes[0]=$bytes[0] -bxor 1
[IO.File]::WriteAllBytes($entry,$bytes)
$start=[Diagnostics.ProcessStartInfo]::new('powershell.exe')
$start.UseShellExecute=$false
$start.CreateNoWindow=$true
$start.RedirectStandardOutput=$true
$start.RedirectStandardError=$true
$start.Arguments='-NoProfile -ExecutionPolicy Bypass -File "'+$repo+'\tools\HelenScriptEngineEvaluation\Test-EngineEvaluation.ps1" -SourceRoot "'+$SourceRoot+'" -OutputRoot "'+$OutputRoot+'\attempt" -Restricted -SupervisorPlatform Win32 -PreparedNativeRoot "'+$PreparedNativeRoot+'" -PackRoot "'+$OutputRoot+'\pack"'
$process=[Diagnostics.Process]::new()
$process.StartInfo=$start
. "$repo\tools\ConsoleProcessPolicy.ps1"
$previousErrorMode=[HelenConsoleProcessPolicy]::SetErrorMode(0x8003)
try {
    if (-not $process.Start()) { throw 'Refusal fixture did not start.' }
    $stdout=$process.StandardOutput.ReadToEndAsync()
    $stderr=$process.StandardError.ReadToEndAsync()
    if (-not $process.WaitForExit(30000)) { $process.Kill(); [void]$process.WaitForExit(5000); throw 'Refusal fixture exceeded deadline.' }
    if (-not [Threading.Tasks.Task]::WaitAll([Threading.Tasks.Task[]]@($stdout,$stderr),5000)) { throw 'Refusal output capture timed out.' }
    [IO.File]::WriteAllText((Join-Path $OutputRoot 'refusal.txt'),$stdout.Result+$stderr.Result)
    if ($process.ExitCode -eq 0 -or $stderr.Result -notmatch 'Proof source digest mismatch' -or (Test-Path -LiteralPath "$OutputRoot\attempt")) {
        throw 'Tampered pack was not rejected before native run setup.'
    }
    Write-Output '{"suite":"PackLaunchRefusal","outcome":"Pass"}'
} finally { $process.Dispose(); [void][HelenConsoleProcessPolicy]::SetErrorMode($previousErrorMode) }
