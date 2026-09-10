param([Parameter(Mandatory=$true)][string]$OutputRoot)
$ErrorActionPreference='Stop'
$root=[IO.Path]::GetFullPath($OutputRoot)
$repo=[IO.Path]::GetFullPath((Join-Path $PSScriptRoot '../..'))
if (-not $root.StartsWith($repo+'\output\',[StringComparison]::OrdinalIgnoreCase) -or (Test-Path -LiteralPath $root)) { throw 'Use a fresh fixture output directory' }
New-Item -ItemType Directory -Path $root | Out-Null
$image=Join-Path $root 'generated-fixture.bin'
New-Item -ItemType File -Path $image | Out-Null
Add-Type -Path "$repo/tools/HelenSandboxProof/FixtureRecoveryOwner.cs"
$original=Get-Acl -LiteralPath $image
$owner=[FixtureRecoveryOwner]::new($image)
try {
    $changed=[Security.AccessControl.FileSecurity]::new()
    $changed.SetSecurityDescriptorSddlForm($original.Sddl,[Security.AccessControl.AccessControlSections]::Access)
    $changed.SetAccessRuleProtection(-not $changed.AreAccessRulesProtected,$true)
    [IO.File]::SetAccessControl($image,$changed)
    if ((Get-Acl -LiteralPath $image).Sddl -ceq $original.Sddl) { throw 'Recovery test did not alter fixture DACL protection' }
    $owner.Recover((Join-Path $root 'ownership.log'))
    if ((Get-Acl -LiteralPath $image).Sddl -cne $original.Sddl) { throw 'External owner did not restore original DACL after supervisor-style mutation' }
} finally {
    $restore=[Security.AccessControl.FileSecurity]::new()
    $restore.SetSecurityDescriptorSddlForm($original.Sddl,[Security.AccessControl.AccessControlSections]::Access)
    [IO.File]::SetAccessControl($image,$restore)
    $owner.Dispose()
}
Write-Output '{"suite":"FixtureRecovery","outcome":"Pass"}'
