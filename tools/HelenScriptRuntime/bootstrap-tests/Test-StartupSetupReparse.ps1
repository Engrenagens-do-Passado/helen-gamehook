param(
    [Parameter(Mandatory=$true)][string]$StageRoot,
    [ValidateSet('Config','Profiles')][string]$Directory='Config'
)
# A redirected receipt directory must be refused before any profile, permission or receipt mutation.
$ErrorActionPreference='Stop'
$repo=[IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..\..\..'))
$stage=[IO.Path]::GetFullPath($StageRoot)
if (-not $stage.StartsWith($repo+'\output\',[StringComparison]::OrdinalIgnoreCase)) { throw 'Use a repository output fixture.' }
$root="$stage\helengamehook"
$config=if ($Directory -eq 'Config') { [IO.Path]::GetFullPath("$root\config") } else { [IO.Path]::GetFullPath("$root\config\startup-profiles") }
$redirected=[IO.Path]::GetFullPath("$root\redirected-config")
$redirectedReceipt=if ($Directory -eq 'Config') { "$redirected\startup-profiles\fixture-subtitle-startup.installation.json" } else { "$redirected\fixture-subtitle-startup.installation.json" }
if (-not $config.StartsWith($stage+'\') -or -not $redirected.StartsWith($stage+'\') -or (Test-Path -LiteralPath $redirected)) {
    throw 'Fixture move must stay in its fresh stage directory.'
}
$worker="$root\script-runtime\worker.exe"
$originalAcl=(Get-Acl -LiteralPath $worker).Sddl
$installed=$false
$linked=$false
Move-Item -LiteralPath $config -Destination $redirected
try {
    New-Item -ItemType Junction -Path $config -Target $redirected | Out-Null
    $linked=$true
    $refused=$false
    try {
        & "$PSScriptRoot\..\Set-StartupScriptInstallation.ps1" -HelenRoot $root -ProfileId fixture-subtitle-startup -Action Install
        $installed=$true
    } catch {
        if (-not $_.Exception.Message.Contains('ordinary directories')) { throw }
        $refused=$true
    }
    if (-not $refused) { throw 'Setup accepted a redirected receipt directory.' }
    if ((Get-Acl -LiteralPath $worker).Sddl -cne $originalAcl -or
        (Test-Path -LiteralPath $redirectedReceipt)) {
        throw 'Refused redirected setup still changed permissions or wrote an ownership receipt.'
    }
} finally {
    try {
        if ($installed) { & "$PSScriptRoot\..\Set-StartupScriptInstallation.ps1" -HelenRoot $root -ProfileId fixture-subtitle-startup -Action Remove }
    } finally {
        # Delete only the junction itself, never recursively delete its target; restore the moved fixture directory.
        if ($linked) { [IO.Directory]::Delete($config) }
        Move-Item -LiteralPath $redirected -Destination $config
    }
}
Write-Output '{"suite":"StartupSetupReparse","outcome":"Pass","stateUnchanged":true}'
