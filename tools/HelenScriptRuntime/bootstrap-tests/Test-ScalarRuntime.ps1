param(
    [Parameter(Mandatory=$true)][string]$StageRoot,
    [ValidateSet('Valid','OutOfRange','WrongType','WrongOwner','WrongHash','Loop','NonzeroExit')][string]$Case='Valid',
    [string]$NonzeroWorkerPath
)
# Tests the actual DLL/proxy/worker chain and checks that installation cleanup restores the exact worker ACL.
$ErrorActionPreference='Stop'
$repo=[IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..\..\..'))
$stage=[IO.Path]::GetFullPath($StageRoot)
if (-not $stage.StartsWith($repo+'\output\',[StringComparison]::OrdinalIgnoreCase)) { throw 'Fixture must be staged under repository output.' }
$root="$stage\helengamehook"
$worker="$root\script-runtime\worker.exe"
$original=(Get-Acl -LiteralPath $worker).Sddl
$installed=$false
$profilePath="$root\config\startup-profiles\fixture-subtitle-startup.json"
$originalProfile=[IO.File]::ReadAllText($profilePath)
$sourcePath="$root\packs\scalar-fixture\scripts\handler.js"
$originalSource=[IO.File]::ReadAllText($sourcePath)
if ($Case -eq 'NonzeroExit') {
    if (-not $NonzeroWorkerPath) { throw 'NonzeroExit requires the deliberately failing worker test binary.' }
    Copy-Item -LiteralPath $NonzeroWorkerPath -Destination $worker
    $profile=$originalProfile | ConvertFrom-Json
    $profile.workerSha256=(Get-FileHash -LiteralPath $worker).Hash
    $originalProfile=$profile | ConvertTo-Json
    [IO.File]::WriteAllText($profilePath,$originalProfile)
}
try {
    & "$repo\tools\HelenScriptRuntime\Set-StartupScriptInstallation.ps1" -HelenRoot $root -ProfileId fixture-subtitle-startup -Action Install
    $installed=$true
    $profile=$originalProfile | ConvertFrom-Json
    switch ($Case) {
        'OutOfRange' { [IO.File]::WriteAllText($sourcePath,'helen.onReady(() => 9);') }
        'WrongType' { [IO.File]::WriteAllText($sourcePath,"helen.onReady(() => '4');") }
        'Loop' { [IO.File]::WriteAllText($sourcePath,'helen.onReady(() => { while(true) {} });') }
        'WrongOwner' { $profile.packId='unauthorized-pack'; [IO.File]::WriteAllText($profilePath,($profile | ConvertTo-Json)) }
        'WrongHash' { $profile.workerSha256='0'*64; [IO.File]::WriteAllText($profilePath,($profile | ConvertTo-Json)) }
    }
    $argument=if ($Case -eq 'Valid') { '--expect-script' } else { '--expect-rejection' }
    & "$repo\games\HelenBatmanAA\scripts\Invoke-BatmanConsoleTool.ps1" -FilePath "$stage\HelenRealRuntimeBootstrapHost.exe" -Arguments @($argument)
    if ($Case -ne 'Valid') {
        $reasons=@{OutOfRange='outside its approved finite bounds';WrongType='finite primitive number';Loop='interrupted';WrongOwner='does not authorize the requesting pack';WrongHash='does not match its approved SHA-256';NonzeroExit='Scalar worker did not exit successfully'}
        $log=[IO.File]::ReadAllText("$root\logs\HelenGameHook.log")
        if (-not $log.Contains($reasons[$Case])) { throw "Host rejected startup for the wrong reason in $Case." }
    }
} finally {
    [IO.File]::WriteAllText($profilePath,$originalProfile)
    [IO.File]::WriteAllText($sourcePath,$originalSource)
    if ($installed) {
        & "$repo\tools\HelenScriptRuntime\Set-StartupScriptInstallation.ps1" -HelenRoot $root -ProfileId fixture-subtitle-startup -Action Remove
        if ((Get-Acl -LiteralPath $worker).Sddl -ne $original) { throw 'Installation cleanup did not restore the worker ACL.' }
    }
}
Write-Output '{"suite":"InstalledScalarRuntime","outcome":"Pass","cleanup":true}'
