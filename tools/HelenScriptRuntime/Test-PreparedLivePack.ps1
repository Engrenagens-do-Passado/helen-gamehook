param(
    [Parameter(Mandatory=$true)][string]$HostBuildRoot,
    [Parameter(Mandatory=$true)][string]$WorkerBuildRoot,
    [Parameter(Mandatory=$true)][string]$OutputRoot,
    [ValidateSet('Valid','WrongHash','ForeignPack','BadSource','Unavailable','PendingRecovery','PersistentOnly','MissingSaved','InvalidSaved','InvalidInitialization','DuplicateMenu','SeparateMenus','InlineMenu','MissingMenuApproval','OwnerTransaction','OwnerMissingFactory','OwnerForeignPack','OwnerForeignSource','GraphicsStartup','GraphicsCodeRejected')][string]$Case='Valid',
    [switch]$RuntimeDll,
    [switch]$GraphicsRequest
)
<# .SYNOPSIS Compiles and loads a neutral split pack through installed live approval; owns only fresh fixture files and its exact temporary container. #>
$ErrorActionPreference='Stop'
if ($GraphicsRequest -and ($Case -ne 'GraphicsStartup' -or -not $RuntimeDll)) { throw 'Graphics request fixture requires GraphicsStartup and RuntimeDll.' }
if ($Case -in @('GraphicsStartup','GraphicsCodeRejected') -and -not $RuntimeDll) { throw 'Graphics startup cases require the actual DLL entry fixture.' }
if ($Case -in @('OwnerTransaction','OwnerMissingFactory','OwnerForeignPack','OwnerForeignSource') -and $RuntimeDll) { throw 'Owner factory cases require the explicit native prepared-session fixture, not an installed recipe implementation.' }
if ($Case -eq 'Unavailable' -and -not $RuntimeDll) { throw 'Unavailable tests the explicit startup-only DLL refusal.' }
if ($Case -eq 'PersistentOnly' -and -not $RuntimeDll) { throw 'PersistentOnly tests standalone native DLL dependency initialization.' }
if ($Case -in @('MissingSaved','InvalidSaved','InvalidInitialization') -and -not $RuntimeDll) { throw 'Saved-state variants currently require the real DLL fixture.' }
if ($Case -in @('DuplicateMenu','SeparateMenus','InlineMenu','MissingMenuApproval') -and -not $RuntimeDll) { throw 'Menu ownership variants test the real DLL activation path.' }
$repo=[IO.Path]::GetFullPath((Join-Path $PSScriptRoot '../..'))
$output=[IO.Path]::GetFullPath($OutputRoot)
if (-not $output.StartsWith($repo+'\output\',[StringComparison]::OrdinalIgnoreCase) -or (Test-Path -LiteralPath $output)) {
    throw 'Require a fresh fixture directory beneath repository output.'
}
$hostBuild=[IO.Path]::GetFullPath($HostBuildRoot)
$workerBuild=[IO.Path]::GetFullPath($WorkerBuildRoot)
foreach ($build in @($hostBuild,$workerBuild)) {
    if (-not $build.StartsWith($repo+'\output\',[StringComparison]::OrdinalIgnoreCase) -or -not (Test-Path -LiteralPath $build)) {
        throw 'Build inputs must be existing repository output directories.'
    }
}
. "$repo/tools/ConsoleProcessPolicy.ps1"
$previousMode=[HelenConsoleProcessPolicy]::SetErrorMode(0x8003)
$process=$null
$recovery=$null
$installed=$false
$started=$false
$cleanup=$false
$failure=$null
try {
    $helen=if ($RuntimeDll) { "$output/game/Binaries/helengamehook" } else { "$output/game/helengamehook" }
    $pack="$helen/packs/neutral-live"
    New-Item -ItemType Directory -Path "$output/bin","$helen/script-runtime","$helen/config/live-profiles","$pack/scripts","$output/game/documents" | Out-Null
    $worker="$helen/script-runtime/HelenLiveWorker.exe"
    $supervisor=if ($RuntimeDll) { "$output/game/Binaries/HelenRealRuntimeBootstrapHost.exe" } else { "$output/bin/HelenPreparedLivePackTests.exe" }
    Copy-Item -LiteralPath "$workerBuild/live/Release/HelenLiveWorker.exe" -Destination $worker
    if ($RuntimeDll) {
        foreach ($name in @('HelenRealRuntimeBootstrapHost.exe','HelenGameHook.dll','dinput8.dll')) {
            Copy-Item -LiteralPath "$hostBuild/Release/$name" -Destination "$output/game/Binaries/$name"
        }
    } else { Copy-Item -LiteralPath "$hostBuild/Release/HelenPreparedLivePackTests.exe" -Destination $supervisor }
    Copy-Item -LiteralPath "$PSScriptRoot/live-tests/neutral-pack/pack.json" -Destination "$pack/pack.json"
    Copy-Item -LiteralPath "$PSScriptRoot/live-tests/neutral-pack/builds" -Destination "$pack/builds" -Recurse
    if ($RuntimeDll) {
        $manifest=Get-Content -LiteralPath "$pack/pack.json" -Raw | ConvertFrom-Json
        $manifest.targets[0].executables=@('HelenRealRuntimeBootstrapHost.exe')
        [IO.File]::WriteAllText("$pack/pack.json",($manifest | ConvertTo-Json -Depth 16))
        $buildManifest=Get-Content -LiteralPath "$pack/builds/retail/build.json" -Raw | ConvertFrom-Json
        $buildManifest.executable='HelenRealRuntimeBootstrapHost.exe'
        $buildManifest.match.fileSize=(Get-Item -LiteralPath $supervisor).Length
        $buildManifest.match.sha256=(Get-FileHash -LiteralPath $supervisor).Hash
        if ($Case -in @('GraphicsStartup','GraphicsCodeRejected')) {
            $graphicsBuild=Get-Content -LiteralPath "$repo/games/HelenBatmanAA/scripts/live-graphics/pack/builds/steam-goty-1.0/build.json" -Raw | ConvertFrom-Json
            if ($graphicsBuild.enableD3d9TextureReplacementHooks -ne $true) { throw 'Graphics runtime fixture requires the pack-owned D3D9 hook declaration.' }
            $buildManifest | Add-Member -NotePropertyName enableD3d9TextureReplacementHooks -NotePropertyValue $true -Force
        }
        if ($Case -eq 'PersistentOnly') { $buildManifest.fileWriteRoutes=@() }
        [IO.File]::WriteAllText("$pack/builds/retail/build.json",($buildManifest | ConvertTo-Json -Depth 16))
        $exports=& 'C:/Program Files/Microsoft Visual Studio/18/Community/VC/Tools/MSVC/14.51.36231/bin/Hostx64/x86/dumpbin.exe' /exports $supervisor
        if ($LASTEXITCODE -ne 0) { throw 'Cannot inspect live host probe export.' }
        $probe=@($exports | Where-Object { $_ -match '^\s+\d+\s+[0-9A-F]+\s+([0-9A-F]{8})\s+_?HelenScriptScaleProbe\s*$' })
        if ($probe.Count -ne 1) { throw 'Require exactly one live host probe export.' }
        $null=$probe[0] -match '^\s+\d+\s+[0-9A-F]+\s+([0-9A-F]{8})\s+'
        $hooks=Get-Content -LiteralPath "$pack/builds/retail/hooks.json" -Raw | ConvertFrom-Json
        $hooks.hooks=@(@{id='liveProbe';module='HelenRealRuntimeBootstrapHost.exe';rva=('0x'+$Matches[1]);expectedBytes='D9E8C39090';action='inline-jump-to-pack-blob';overwriteLength=5;resumeOffsetFromTarget=5;blob=@{assetPath='assets/probe.bin';entryOffset=0;relocations=@(@{offset=2;encoding='abs32';source=@{kind='runtime-slot';slot='hud.scale'}})}})
        New-Item -ItemType Directory -Path "$pack/builds/retail/assets" | Out-Null
        [IO.File]::WriteAllBytes("$pack/builds/retail/assets/probe.bin",[byte[]]@(0xD9,0x05,0,0,0,0,0xC3))
        if ($Case -in @('InlineMenu','SeparateMenus','MissingMenuApproval')) {
            $menuProbe=@($exports | Where-Object { $_ -match '^\s+\d+\s+[0-9A-F]+\s+([0-9A-F]{8})\s+HelenMenuCallProbe\s*$' })
            if ($menuProbe.Count -ne 1) { throw 'Require exactly one generic inline menu probe export.' }
            $null=$menuProbe[0] -match '^\s+\d+\s+[0-9A-F]+\s+([0-9A-F]{8})\s+'
            $menuHook=@{id='menu.shared';shared=$true;requiresLiveInterface='neutral.numeric';module='HelenRealRuntimeBootstrapHost.exe';rva=('0x'+$Matches[1]);expectedBytes='8B118B5204';action='inline-jump-to-pack-blob';overwriteLength=5;resumeOffsetFromTarget=5;blob=@{assetPath='assets/menu.bin';entryOffset=0;relocations=@(@{offset=1;encoding='abs32';source=@{kind='module-export';module='HelenGameHook.dll';export='HelenMenuDispatch'}},@{offset=6;encoding='rel32';source=@{kind='hook-resume'}})}}
            [IO.File]::WriteAllBytes("$pack/builds/retail/assets/menu.bin",[byte[]]@(0xBA,0,0,0,0,0xE9,0,0,0,0))
            $hooks.hooks += $menuHook
        }
        [IO.File]::WriteAllText("$pack/builds/retail/hooks.json",($hooks | ConvertTo-Json -Depth 16))
        if ($Case -in @('GraphicsStartup','GraphicsCodeRejected')) {
            & "$PSScriptRoot/bootstrap-tests/Stage-GraphicsStartupFixture.ps1" -Pack $pack -Exports $exports -WrongCode:($Case -eq 'GraphicsCodeRejected')
        }
    }
    & node "$repo/tools/HelenScriptAuthoringProof/node_modules/typescript/bin/tsc" --strict --target ES2022 --lib ES2022 --module none --ignoreDeprecations 6.0 --outFile "$pack/scripts/handler.js" "$PSScriptRoot/live-tests/neutral-pack/handler.ts"
    if ($LASTEXITCODE -ne 0) { throw 'Neutral TypeScript compilation failed.' }
    [IO.File]::WriteAllText("$output/game/preferences.ini","[Visual]`r`nEnabled=False`r`n")
    $initialFont=if ($Case -eq 'MissingSaved') { "[HUD]`r`nOther=7`r`n" } elseif ($Case -eq 'InvalidSaved') { "[HUD]`r`nFont=oops`r`n" } else { "[HUD]`r`nFont=7`r`n" }
    [IO.File]::WriteAllText("$output/game/font.ini",$initialFont)
    if ($Case -eq 'PendingRecovery') { [IO.File]::WriteAllText("$output/game/missing-font.ini.helenhook-recovery.json",'unresolved fixture evidence') }
    $profile=Get-Content -LiteralPath "$PSScriptRoot/live-tests/neutral-profile.json" -Raw | ConvertFrom-Json
    if ($Case -in @('GraphicsStartup','GraphicsCodeRejected')) {
        $graphicsFields=Get-Content -LiteralPath "$pack/builds/retail/recipes/graphics.apply/config-fields.json" -Raw | ConvertFrom-Json
        $graphicsCodec=Get-Content -LiteralPath "$pack/builds/retail/recipes/graphics.apply/state-codec.json" -Raw | ConvertFrom-Json
        $mask=@{minimum=0;maximum=$graphicsFields.allowedMask;integerOnly=$true}
        $menuFields=@($graphicsCodec.fields | ForEach-Object { @{minimum=$_.minimum;maximum=$_.maximum;integerOnly=$true} })
        $nativeFields=@($graphicsFields.fields | ForEach-Object { @{minimum=$_.minimum;maximum=$_.maximum;integerOnly=$true} })
        $profile.events += @{id=31;name='graphics.apply';inputs=(@($mask)+$menuFields+$menuFields+@($nativeFields[-1]));outputs=(@($mask)+$nativeFields);target=@{kind='owner-transaction';recipe='graphics.apply'}}
        $profile.menu.bindings += @{name='Helen_ReadGraphicsWidth';kind='read-owner-state';target='graphics.apply';field=12}
        if ($GraphicsRequest) {
            $accessPath="$pack/builds/retail/recipes/graphics.apply/config-access.json"
            $access=Get-Content -LiteralPath $accessPath -Raw | ConvertFrom-Json
            $access.filename=@{rva=4294967292;capacity=2}
            [IO.File]::WriteAllText($accessPath,($access | ConvertTo-Json -Depth 16))
            $profile.menu.bindings += @{name='Helen_ApplyGraphics';kind='submit';target='graphics.apply'}
        }
    }
    if ($Case -in @('OwnerTransaction','OwnerMissingFactory','OwnerForeignPack','OwnerForeignSource')) {
        $profile.events += @{id=31;name='owner.apply';inputs=@(@{minimum=0;maximum=100;integerOnly=$true});outputs=@(@{minimum=0;maximum=100;integerOnly=$true});target=@{kind='owner-transaction';recipe='fixture.apply'}}
        $profile.menu.bindings += @{name='Helen_ApplyOwner';kind='submit';target='owner.apply'}
        $profile.menu.bindings += @{name='Helen_ReadOwner';kind='read-owner-state';target='fixture.apply';field=0}
        $profile.menu.bindings += @{name='Helen_CaptureModes';kind='capture-owner-catalog';target='fixture.apply';field=0}
        $profile.menu.bindings += @{name='Helen_ReadMode';kind='read-owner-catalog';target='fixture.apply';field=0}
    }
    if ($Case -eq 'PersistentOnly') { $profile.events=@($profile.events | Where-Object { $_.id -ne 17 }) }
    $workerHash=(Get-FileHash -LiteralPath $worker).Hash
    $originalAcl=(Get-Acl -LiteralPath $worker).Sddl
    $profile.workerSha256=$workerHash
    $profile.containerName='HelenHook.Script.'+[Guid]::NewGuid().ToString('N')
    $approvedProfile=$profile | ConvertTo-Json -Depth 16
    $profilePath="$helen/config/live-profiles/neutral.live.json"
    [IO.File]::WriteAllText($profilePath,$approvedProfile)
    Add-Type -Path "$repo/tools/HelenSandboxProof/FixtureRecoveryOwner.cs"
    $recovery=[FixtureRecoveryOwner]::new($worker)
    & "$PSScriptRoot/Set-StartupScriptInstallation.ps1" -HelenRoot $helen -ProfileId neutral.live -Kind Live -Action Install
    $installed=$true
    if ($Case -eq 'WrongHash') { $profile.workerSha256='0'*64 }
    elseif ($Case -in @('ForeignPack','OwnerForeignPack')) { $profile.packId='foreign-pack' }
    elseif ($Case -eq 'BadSource') { [IO.File]::WriteAllText("$pack/scripts/handler.js",'throw new Error("prepared source failure");') }
    elseif ($Case -eq 'InvalidInitialization') { [IO.File]::WriteAllText("$pack/scripts/handler.js",'helen.onEvent(function () { return [9]; });') }
    elseif ($Case -eq 'MissingMenuApproval') { $profile.PSObject.Properties.Remove('menu') }
    [IO.File]::WriteAllText($profilePath,($profile | ConvertTo-Json -Depth 16))
    if ($Case -in @('DuplicateMenu','SeparateMenus')) {
        # Both test profiles use the fixture-owned installed identity. Duplicate claims must reject before Start; distinct claims exercise two actual sessions.
        $otherPack="$helen/packs/neutral-other"
        New-Item -ItemType Directory -Path "$otherPack/builds/retail","$otherPack/scripts" | Out-Null
        $otherManifest=Get-Content -LiteralPath "$pack/pack.json" -Raw | ConvertFrom-Json
        $otherManifest.id='neutral-other'
        $otherManifest.name='Second neutral callback owner'
        [IO.File]::WriteAllText("$otherPack/pack.json",($otherManifest | ConvertTo-Json -Depth 16))
        $otherBuild=Get-Content -LiteralPath "$pack/builds/retail/build.json" -Raw | ConvertFrom-Json
        $otherBuild.liveScripts=@('neutral.other')
        $otherBuild.persistentIniSettings=@()
        $otherBuild.fileWriteRoutes=@()
        [IO.File]::WriteAllText("$otherPack/builds/retail/build.json",($otherBuild | ConvertTo-Json -Depth 16))
        [IO.File]::WriteAllText("$otherPack/builds/retail/hooks.json",'{"runtimeSlots":[{"id":"other.scale","type":"float32","initialValue":1}],"hooks":[]}')
        [IO.File]::WriteAllText("$otherPack/scripts/handler.js",'throw new Error("duplicate callback admission incorrectly started a worker");')
        $otherProfile=$approvedProfile | ConvertFrom-Json
        $otherProfile.id='neutral.other'
        $otherProfile.packId='neutral-other'
        $otherProfile.events=@($otherProfile.events | Where-Object { $_.id -eq 9 })
        $otherProfile.events[0].target.slot='other.scale'
        $otherProfile.menu.bindings=@(@{name='Helen_ReadScale';kind='read-scalar';target='other.scale'})
        if ($Case -eq 'SeparateMenus') {
            [IO.File]::WriteAllText("$otherPack/scripts/handler.js",'helen.onEvent(function () { return [6]; });')
            $otherProfile.menu.bindings=@(@{name='Helen_ReadOther';kind='read-scalar';target='other.scale'},@{name='Helen_ChangeOther';kind='submit';target='scale.change'})
            New-Item -ItemType Directory -Path "$otherPack/builds/retail/assets" | Out-Null
            Copy-Item -LiteralPath "$pack/builds/retail/assets/menu.bin" -Destination "$otherPack/builds/retail/assets/menu.bin"
            $otherHooks=@{runtimeSlots=@(@{id='other.scale';type='float32';initialValue=1});hooks=@($menuHook)}
            [IO.File]::WriteAllText("$otherPack/builds/retail/hooks.json",($otherHooks | ConvertTo-Json -Depth 16))
        }
        [IO.File]::WriteAllText("$helen/config/live-profiles/neutral.other.json",($otherProfile | ConvertTo-Json -Depth 16))
        [IO.File]::WriteAllText("$helen/config/packs.json",'{"enabledPacksByExecutable":{"HelenRealRuntimeBootstrapHost.exe":["neutral-live","neutral-other"]}}')
    }
    $start=[Diagnostics.ProcessStartInfo]::new($supervisor)
    $start.UseShellExecute=$false
    $start.CreateNoWindow=$true
    $start.RedirectStandardOutput=$true
    $start.RedirectStandardError=$true
    $start.Arguments=if ($RuntimeDll) { if ($GraphicsRequest) { '--expect-graphics-request' } elseif ($Case -eq 'Valid') { '--expect-live' } elseif ($Case -eq 'GraphicsStartup') { '--expect-graphics-startup' } elseif ($Case -eq 'PersistentOnly') { '--expect-persistent-only' } elseif ($Case -eq 'MissingSaved') { '--expect-missing-saved' } elseif ($Case -eq 'SeparateMenus') { '--expect-multiple-menus' } elseif ($Case -eq 'InlineMenu') { '--expect-inline-menu' } else { '--expect-rejection' } } else { '"'+$output+'" '+$Case }
    $process=[Diagnostics.Process]::new()
    $process.StartInfo=$start
    if (-not $process.Start()) { throw 'Prepared live fixture did not start.' }
    $started=$true
    $stdout=$process.StandardOutput.ReadToEndAsync()
    $stderr=$process.StandardError.ReadToEndAsync()
    if (-not $process.WaitForExit(20000)) { throw 'Prepared live fixture exceeded its outer deadline.' }
    if (-not [Threading.Tasks.Task]::WaitAll([Threading.Tasks.Task[]]@($stdout,$stderr),5000)) { throw 'Fixture output capture exceeded its deadline.' }
    [IO.File]::WriteAllText("$output/stdout.txt",$stdout.Result)
    [IO.File]::WriteAllText("$output/stderr.txt",$stderr.Result)
    if ($process.ExitCode -ne 0 -or $stderr.Result.Length -ne 0) {
        throw 'Prepared live fixture failed; inspect captured output.'
    }
    if ($RuntimeDll) {
        $result=$stdout.Result | ConvertFrom-Json
        $expectedSuite=if ($Case -in @('Valid','PersistentOnly','MissingSaved','SeparateMenus','InlineMenu','GraphicsStartup')) { 'RealRuntimeLive' } else { 'RealRuntimeScriptRejection' }
        if ($result.suite -cne $expectedSuite -or $result.outcome -cne 'Pass') { throw 'Unexpected real DLL evidence.' }
        if ($GraphicsRequest -and $result.graphicsRequestRejected -ne $true) { throw 'Missing actual DLL graphics request evidence.' }
        if ([IO.File]::ReadAllText("$output/game/preferences.ini") -cne "[Visual]`r`nEnabled=False`r`n") { throw 'Real DLL changed persistent fixture INI.' }
        if ($Case -in @('Valid','PersistentOnly','MissingSaved','SeparateMenus','InlineMenu','GraphicsStartup')) {
            $finalFont=if ($Case -eq 'MissingSaved') { "[HUD]`r`nOther=7`r`nFont=8" } else { "[HUD]`r`nFont=8" }
            if ([IO.File]::ReadAllText("$output/game/font.ini") -cne $finalFont -or
                (Test-Path -LiteralPath "$output/game/font.ini.helenhook-recovery.json")) { throw 'Real DLL did not complete persistent publication and cleanup.' }
            if ($Case -ne 'PersistentOnly') {
                $overlays=@(Get-ChildItem -LiteralPath "$helen/cache" -Recurse -File -Filter route_0.dat)
                if ($overlays.Count -ne 1 -or [IO.File]::ReadAllText($overlays[0].FullName) -cne "[Visual]`r`nEnabled=True`r`n") { throw 'Real DLL did not publish its session-only INI.' }
            }
        } else {
            if ([IO.File]::ReadAllText("$output/game/font.ini") -cne $initialFont) { throw 'Rejected DLL activation changed persistent fixture bytes.' }
            $reason=@{WrongHash='approved SHA-256';ForeignPack='requesting pack/build/lifecycle';BadSource='prepared source failure';Unavailable='activation is not available';PendingRecovery='unresolved recovery evidence';InvalidSaved='not an exact int32';InvalidInitialization='host-approved numeric constraint';DuplicateMenu='Live profiles claim the same menu callback';MissingMenuApproval='Hook requires independently approved live menu ownership';GraphicsCodeRejected='Loaded main-image code differs from the approved expected bytes'}[$Case]
            if (-not ([IO.File]::ReadAllText("$helen/logs/HelenGameHook.log")).Contains($reason)) { throw 'Real DLL rejected for the wrong reason.' }
        }
    } else {
        $expectedPrepared=if ($Case -eq 'OwnerTransaction') { "PREPARED_OWNER_MESSAGE_PASS`r`nPREPARED_LIVE_PACK_PASS" } else { 'PREPARED_LIVE_PACK_PASS' }
        if ($stdout.Result.Trim() -cne $expectedPrepared) { throw 'Unexpected prepared session evidence.' }
    }
    if ($Case -eq 'PendingRecovery' -and [IO.File]::ReadAllText("$output/game/missing-font.ini.helenhook-recovery.json") -cne 'unresolved fixture evidence') {
        throw 'Admission changed foreign recovery evidence.'
    }
} catch { $failure=$_.ToString() }
finally {
    try {
        if ($started -and -not $process.HasExited) {
            $process.Kill()
            if (-not $process.WaitForExit(5000)) { throw 'Owned fixture supervisor remains alive.' }
        }
        # Recovery accepts only exact worker identity records here; installed-profile cleanup stays receipt-owned below.
        if ($null -ne $recovery) { $recovery.Recover("$output/ownership.log") }
        if ($installed) {
            [IO.File]::WriteAllText($profilePath,$approvedProfile)
            & "$PSScriptRoot/Set-StartupScriptInstallation.ps1" -HelenRoot $helen -ProfileId neutral.live -Kind Live -Action Remove
            $receipt=Get-Content -LiteralPath "$helen/config/live-profiles/neutral.live.installation.json" -Raw | ConvertFrom-Json
            if ($receipt.phase -cne 'Removed' -or (Get-Acl -LiteralPath $worker).Sddl -cne $originalAcl -or
                (Get-FileHash -LiteralPath $worker).Hash -cne $workerHash) { throw 'Fixture cleanup did not preserve exact worker bytes and permissions.' }
        }
        $cleanup=$true
    } catch { $failure=([string]$failure)+"`nCLEANUP_FAILURE: "+$_.ToString() }
    finally {
        if ($null -ne $recovery) { $recovery.Dispose() }
        if ($null -ne $process) { $process.Dispose() }
        [void][HelenConsoleProcessPolicy]::SetErrorMode($previousMode)
    }
}
$report=[ordered]@{outcome=$(if ($failure) {'Fail'} else {'Pass'});case=$Case;cleanup=$cleanup;failure=$failure;scope='Actual neutral split pack and installed live approval; no Batman installation changes';workerSha256=$workerHash}
$report.runtimeDll=[bool]$RuntimeDll
$report.graphicsRequest=[bool]$GraphicsRequest
if ($RuntimeDll -and (Test-Path -LiteralPath "$output/game/Binaries/HelenGameHook.dll")) { $report.runtimeSha256=(Get-FileHash -LiteralPath "$output/game/Binaries/HelenGameHook.dll").Hash }
if ($null -ne $supervisor -and (Test-Path -LiteralPath $supervisor)) { $report.hostSha256=(Get-FileHash -LiteralPath $supervisor).Hash }
if ($null -ne $pack -and (Test-Path -LiteralPath "$pack/scripts/handler.js")) { $report.sourceSha256=(Get-FileHash -LiteralPath "$pack/scripts/handler.js").Hash }
if (Test-Path -LiteralPath $output) { [IO.File]::WriteAllText("$output/report.json",($report | ConvertTo-Json)) }
$report | ConvertTo-Json
if ($failure) { exit 1 }
