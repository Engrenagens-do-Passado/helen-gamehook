param([Parameter(Mandatory=$true)][string]$OutputRoot)
$ErrorActionPreference='Stop'
. "$PSScriptRoot\Assert-ProofPack.ps1"
& "$PSScriptRoot\Build-FixturePack.ps1" -OutputRoot $OutputRoot
$source=[IO.File]::ReadAllBytes((Join-Path $OutputRoot 'handler.js'))
$raw=[IO.File]::ReadAllText((Join-Path $OutputRoot 'manifest.json'))
$valid=Assert-ProofPack -ManifestText $raw -SourceBytes $source
if ([Convert]::FromBase64String($valid.SourceBase64).Length -ne $source.Length) { throw 'Valid pack source changed.' }

# @brief Requires malformed manifest/source pairs to fail with the validator's explicit data-error category.
function Assert-RejectedPack([string]$ManifestText,[byte[]]$SourceBytes) {
    $rejected=$false
    try { [void](Assert-ProofPack -ManifestText $ManifestText -SourceBytes $SourceBytes) }
    catch [IO.InvalidDataException] { $rejected=$true }
    if (-not $rejected) { throw 'Invalid fixture pack was accepted.' }
}

$tampered=[byte[]]$source.Clone()
$tampered[0]=$tampered[0] -bxor 1
Assert-RejectedPack $raw $tampered
Assert-RejectedPack $raw ([byte[]]::new(4089))
Assert-RejectedPack $raw ([byte[]]@())
Assert-RejectedPack '{broken' $source
Assert-RejectedPack ($raw -replace '"schema":1','"schema":true') $source
Assert-RejectedPack ($raw -replace '"schema":1','"schema":1,"schema":1') $source
Assert-RejectedPack ($raw -replace 'helen.proof.v1','helen.proof.v2') $source
Assert-RejectedPack ($raw -replace 'handler.js','../handler.js') $source
Assert-RejectedPack ($raw -replace 'fixture.readSnapshot','memory.write') $source
Assert-RejectedPack ($raw -replace '"capabilities":\["fixture.readSnapshot"\]','"capabilities":"fixture.readSnapshot"') $source
Assert-RejectedPack ($raw -replace '"schema":1','"schema":1,"extra":0') $source
Assert-RejectedPack ($raw -replace '"schema":1','"Schema":1') $source
Write-Output '{"suite":"ProofPackValidation","outcome":"Pass"}'
