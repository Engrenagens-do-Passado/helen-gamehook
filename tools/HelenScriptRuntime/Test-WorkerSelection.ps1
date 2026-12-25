param(
    [Parameter(Mandatory=$true)][string]$BuildRoot,
    [Parameter(Mandatory=$true)][string]$PolicyBundle,
    [Parameter(Mandatory=$true)][string]$WorkerImage,
    [Parameter(Mandatory=$true)][string]$OutputRoot
)
<# .SYNOPSIS Verifies explicit worker identity rejection before fixture directories, profiles or processes are created. #>
$ErrorActionPreference='Stop'
$runner=Join-Path $PSScriptRoot 'Test-LiveWorker.ps1'
if (Test-Path -LiteralPath $OutputRoot) { throw 'Worker-selection tests require a fresh output path.' }
$actualHash=(Get-FileHash -LiteralPath $WorkerImage).Hash
$cases=@(
    @{ Name='mismatch'; Arguments=@{WorkerImage=$WorkerImage;ExpectedWorkerSha256=('0'*64)}; Message='Explicit worker image does not match its expected SHA-256.' },
    @{ Name='missing-hash'; Arguments=@{WorkerImage=$WorkerImage}; Message='Explicit worker selection requires both WorkerImage and ExpectedWorkerSha256.' },
    @{ Name='missing-image'; Arguments=@{ExpectedWorkerSha256=$actualHash}; Message='Explicit worker selection requires both WorkerImage and ExpectedWorkerSha256.' }
)
foreach ($case in $cases) {
    $destination=Join-Path $OutputRoot $case.Name
    $arguments=$case.Arguments
    $observed=$null
    try { & $runner -BuildRoot $BuildRoot -PolicyBundle $PolicyBundle -OutputRoot $destination @arguments }
    catch { $observed=$_.Exception.Message }
    if ($observed -cne $case.Message) { throw "Wrong refusal for $($case.Name): $observed" }
    if (Test-Path -LiteralPath $destination) { throw "Rejected worker created fixture state: $destination" }
}
if ((Get-FileHash -LiteralPath $WorkerImage).Hash -cne $actualHash) { throw 'Worker-selection rejection changed the source image.' }
Write-Output 'EXPLICIT_WORKER_SELECTION_REJECTION_PASS'
