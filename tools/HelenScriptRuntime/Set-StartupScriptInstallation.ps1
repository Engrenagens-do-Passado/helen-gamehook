param(
    [Parameter(Mandatory=$true)][string]$HelenRoot,
    [Parameter(Mandatory=$true)][string]$ProfileId,
    [Parameter(Mandatory=$true)][ValidateSet('Install','Remove')][string]$Action,
    [ValidateSet('Startup','Live')][string]$Kind='Startup'
)
$ErrorActionPreference='Stop'
if ($ProfileId -cnotmatch '^[a-z0-9_-][a-z0-9._-]{0,127}$') { throw 'Invalid script profile identifier.' }
$root=[IO.Path]::GetFullPath($HelenRoot)
if ($root -notmatch '^[A-Za-z]:\\' -or $root.EndsWith('\')) { throw 'Require a local helengamehook directory, not a drive root.' }
$profileDirectory=if ($Kind -eq 'Live') { "$root\config\live-profiles" } else { "$root\config\startup-profiles" }
$profileLimit=if ($Kind -eq 'Live') { 65536 } else { 16384 }
$profilePath="$profileDirectory\$ProfileId.json"
if ((Get-Item -LiteralPath $profilePath).Length -gt $profileLimit) { throw 'Script profile exceeds its size limit.' }
$profile=Get-Content -LiteralPath $profilePath -Raw | ConvertFrom-Json
if ($profile.schemaVersion -ne 1 -or $profile.id -cne $ProfileId -or
    $profile.containerName -cnotmatch '^HelenHook\.Script\.[0-9a-f]{32}$' -or
    $profile.workerSha256 -cnotmatch '^[0-9A-F]{64}$' -or
    $profile.worker -cnotmatch '^script-runtime/[a-zA-Z0-9_-]+\.exe$') {
    throw 'Setup requires a valid host-approved profile and a directly contained script-runtime executable.'
}
if (-not ('StartupScriptSetupNative' -as [type])) { Add-Type -Path "$PSScriptRoot\StartupScriptSetupNative.cs" }
$worker=[IO.Path]::GetFullPath((Join-Path $root $profile.worker))
$receiptPath="$profileDirectory\$ProfileId.installation.json"
$pins=[Collections.Generic.List[IDisposable]]::new()
$stream=$null
try {
    # Pin each ancestor before opening its child; neither setup nor removal can be redirected via a renamed ancestor.
    $current=[IO.Path]::GetPathRoot($worker)
    $pins.Add([StartupScriptSetupNative]::Pin($current,$true))
    $relative=[IO.Path]::GetDirectoryName($worker).Substring($current.Length)
    foreach ($part in $relative.Split('\')) {
        $current=Join-Path $current $part
        $pins.Add([StartupScriptSetupNative]::Pin($current,$true))
    }
    # Receipt moves/writes stay in ordinary pinned descendants of the already pinned installation root.
    $pins.Add([StartupScriptSetupNative]::Pin("$root\config",$true))
    $pins.Add([StartupScriptSetupNative]::PinReceiptDirectory($profileDirectory))
    $image=[StartupScriptSetupNative]::Pin($worker,$false)
    $stream=[IO.FileStream]::new($image,[IO.FileAccess]::Read)
    $sha=[Security.Cryptography.SHA256]::Create()
    try { $actualHash=[BitConverter]::ToString($sha.ComputeHash($stream)).Replace('-','') }
    finally { $sha.Dispose() }
    if ($actualHash -cne $profile.workerSha256) { throw 'Worker bytes differ from the independently installed profile approval.' }
    $sid=[StartupScriptSetupNative]::Derive($profile.containerName)
    if ($Action -eq 'Install') {
        $original=(Get-Acl -LiteralPath $worker).Sddl
        if (Test-Path -LiteralPath $receiptPath) {
            if (([IO.File]::GetAttributes($receiptPath) -band [IO.FileAttributes]::ReparsePoint) -ne 0) {
                throw 'Reinstall requires an ordinary ownership receipt, not a reparse point.'
            }
            $previous=Get-Content -LiteralPath $receiptPath -Raw | ConvertFrom-Json
            if ($previous.schemaVersion -ne 1 -or $previous.phase -cne 'Removed' -or
                $previous.worker -cne $worker -or $previous.sha256 -cne $actualHash -or
                $previous.containerName -cne $profile.containerName -or $previous.originalSddl -cne $original) {
                throw 'Reinstall requires a completed removal receipt with unchanged worker identity and permissions.'
            }
            # Preserve completed ownership history; never archive an active or ambiguous installation.
            $archivePath="$profileDirectory\$ProfileId.installation.history.$([Guid]::NewGuid().ToString('N')).json"
            [IO.File]::Move($receiptPath,$archivePath)
        }
        $updated=Get-Acl -LiteralPath $worker
        $updated.AddAccessRule([Security.AccessControl.FileSystemAccessRule]::new($sid,[Security.AccessControl.FileSystemRights]::ReadAndExecute,[Security.AccessControl.AccessControlType]::Allow))
        $receipt=[ordered]@{schemaVersion=1;worker=$worker;sha256=$actualHash;containerName=$profile.containerName;originalSddl=$original;installedSddl=$updated.Sddl;phase='Prepared'}
        # CreateNew still refuses competing setup; completed historical ownership was archived above.
        $receiptFile=[IO.FileStream]::new($receiptPath,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::None)
        try {
            $bytes=[Text.Encoding]::UTF8.GetBytes(($receipt | ConvertTo-Json))
            $receiptFile.Write($bytes,0,$bytes.Length)
            $receiptFile.Flush($true)
        } finally { $receiptFile.Dispose() }
        $created=$false
        try {
            [StartupScriptSetupNative]::Create($profile.containerName)
            $created=$true
            $receipt.phase='ProfileCreated'
            [IO.File]::WriteAllText($receiptPath,($receipt | ConvertTo-Json))
            Set-Acl -LiteralPath $worker -AclObject $updated
            if ((Get-Acl -LiteralPath $worker).Sddl -cne $receipt.installedSddl) { throw 'Worker permission verification failed.' }
            $receipt.phase='Installed'
            [IO.File]::WriteAllText($receiptPath,($receipt | ConvertTo-Json))
        } catch {
            if ($created) {
                $restored=[Security.AccessControl.FileSecurity]::new()
                $restored.SetSecurityDescriptorSddlForm($original)
                Set-Acl -LiteralPath $worker -AclObject $restored
                [StartupScriptSetupNative]::Remove($profile.containerName)
                $receipt.phase='RolledBack'
            } else { $receipt.phase='CreationRejected' }
            [IO.File]::WriteAllText($receiptPath,($receipt | ConvertTo-Json))
            throw
        }
        Write-Output "Prepared $Kind profile $ProfileId. Ownership receipt: $receiptPath"
    } else {
        $receipt=Get-Content -LiteralPath $receiptPath -Raw | ConvertFrom-Json
        if ($receipt.schemaVersion -ne 1 -or $receipt.worker -cne $worker -or $receipt.sha256 -cne $actualHash -or
            $receipt.containerName -cne $profile.containerName -or $receipt.phase -notin @('Installed','ProfileCreated')) {
            throw 'Removal requires an exact successful ownership receipt; interrupted or changed setup needs inspection.'
        }
        $currentSddl=(Get-Acl -LiteralPath $worker).Sddl
        if ($currentSddl -cne $receipt.installedSddl -and $currentSddl -cne $receipt.originalSddl) {
            throw 'Worker permissions changed after installation; refusing to overwrite unrelated ACL changes.'
        }
        $restored=[Security.AccessControl.FileSecurity]::new()
        $restored.SetSecurityDescriptorSddlForm($receipt.originalSddl)
        Set-Acl -LiteralPath $worker -AclObject $restored
        if ((Get-Acl -LiteralPath $worker).Sddl -cne $receipt.originalSddl) { throw 'Original worker ACL was not restored.' }
        [StartupScriptSetupNative]::Remove($profile.containerName)
        $receipt.phase='Removed'
        [IO.File]::WriteAllText($receiptPath,($receipt | ConvertTo-Json))
        Write-Output "Removed owned $Kind profile $ProfileId; original worker permissions restored. Receipt retained."
    }
} finally {
    if ($null -ne $stream) { $stream.Dispose() }
    for ($index=$pins.Count-1; $index -ge 0; --$index) { $pins[$index].Dispose() }
}
