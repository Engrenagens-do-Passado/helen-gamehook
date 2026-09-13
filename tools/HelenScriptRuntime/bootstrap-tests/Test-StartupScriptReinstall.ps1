param([Parameter(Mandatory=$true)][string]$StageRoot)
# Exercises two complete setup/runtime/removal cycles, preserving the first ownership receipt byte-for-byte.
$ErrorActionPreference='Stop'
$stage=[IO.Path]::GetFullPath($StageRoot)
$receiptPath="$stage\helengamehook\config\startup-profiles\fixture-subtitle-startup.installation.json"
& "$PSScriptRoot\Test-ScalarRuntime.ps1" -StageRoot $stage
$firstReceipt=[IO.File]::ReadAllText($receiptPath)
if (($firstReceipt | ConvertFrom-Json).phase -ne 'Removed') { throw 'First cycle did not complete removal.' }
# Refusal must preserve both the suspect receipt and existing permissions; no new profile should be adopted.
$worker="$stage\helengamehook\script-runtime\worker.exe"
$originalAcl=(Get-Acl -LiteralPath $worker).Sddl
foreach ($caseName in @('Installed','Prepared','ProfileCreated','RolledBack','CreationRejected','WrongHash','WrongPath','WrongContainer','WrongAcl','WrongSchema')) {
    $suspect=$firstReceipt | ConvertFrom-Json
    switch ($caseName) {
        'WrongHash' { $suspect.sha256='0'*64 }
        'WrongPath' { $suspect.worker='C:\unrelated\worker.exe' }
        'WrongContainer' { $suspect.containerName='HelenHook.Script.'+('0'*32) }
        'WrongAcl' { $suspect.originalSddl='D:P' }
        'WrongSchema' { $suspect.schemaVersion=2 }
        default { $suspect.phase=$caseName }
    }
    $suspectText=$suspect | ConvertTo-Json
    [IO.File]::WriteAllText($receiptPath,$suspectText)
    try {
        $refused=$false
        try {
            & "$PSScriptRoot\..\Set-StartupScriptInstallation.ps1" -HelenRoot "$stage\helengamehook" -ProfileId fixture-subtitle-startup -Action Install
        } catch {
            if (-not $_.Exception.Message.Contains('completed removal receipt')) { throw }
            $refused=$true
        }
        if (-not $refused -or [IO.File]::ReadAllText($receiptPath) -cne $suspectText -or (Get-Acl -LiteralPath $worker).Sddl -cne $originalAcl) {
            throw "Unsafe receipt was adopted or state changed in $caseName."
        }
        if (@(Get-ChildItem -LiteralPath ([IO.Path]::GetDirectoryName($receiptPath)) -Filter 'fixture-subtitle-startup.installation.history.*.json' -File).Count -ne 0) {
            throw "Unsafe receipt was archived in $caseName."
        }
    } finally { [IO.File]::WriteAllText($receiptPath,$firstReceipt) }
}
& "$PSScriptRoot\Test-ScalarRuntime.ps1" -StageRoot $stage
$archives=@(Get-ChildItem -LiteralPath ([IO.Path]::GetDirectoryName($receiptPath)) -Filter 'fixture-subtitle-startup.installation.history.*.json' -File)
if ($archives.Count -ne 1 -or [IO.File]::ReadAllText($archives[0].FullName) -cne $firstReceipt) {
    throw 'Reinstall did not preserve the exact prior ownership receipt.'
}
if ((Get-Content -LiteralPath $receiptPath -Raw | ConvertFrom-Json).phase -ne 'Removed') {
    throw 'Second installation was not cleanly removed.'
}
Write-Output '{"suite":"StartupScriptReinstall","outcome":"Pass","cycles":2,"refusedUnsafeReceipts":10,"historyPreserved":true}'
