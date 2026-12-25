param(
    [Parameter(Mandatory=$true)][string]$CandidateRoot,
    [Parameter(Mandatory=$true)][string]$HostBuildRoot,
    [Parameter(Mandatory=$true)][string]$OutputRoot,
    [switch]$Combined,
    [switch]$Fullscreen,
    [string]$ComponentsRoot
)
<# .SYNOPSIS Runs the unchanged Batman graphics handler through the normal DLL against explicitly staged main-image fixture bindings. #>
$ErrorActionPreference='Stop'
if ($Combined -and $Fullscreen) { throw 'Fullscreen is a separate explicit fixture run.' }
$repo=[IO.Path]::GetFullPath((Join-Path $PSScriptRoot '../../..'))
$candidate=[IO.Path]::GetFullPath($CandidateRoot)
$hostBuild=[IO.Path]::GetFullPath($HostBuildRoot)
$output=[IO.Path]::GetFullPath($OutputRoot)
foreach ($inputRoot in @($candidate,$hostBuild)) {
    if (-not $inputRoot.StartsWith($repo+'\output\',[StringComparison]::OrdinalIgnoreCase) -or -not (Test-Path -LiteralPath $inputRoot)) { throw 'Require repository-local existing inputs.' }
}
if (-not $output.StartsWith($repo+'\output\',[StringComparison]::OrdinalIgnoreCase) -or (Test-Path -LiteralPath $output)) { throw 'Require fresh repository-local output.' }
if ($Combined) {
    $components=if ($ComponentsRoot) { [IO.Path]::GetFullPath($ComponentsRoot) } else { [IO.Path]::GetDirectoryName($candidate) }
    if (-not $components.StartsWith($repo+'\output\',[StringComparison]::OrdinalIgnoreCase) -or -not (Test-Path -LiteralPath $components)) { throw 'Require repository-local component provenance.' }
    & node "$repo/games/HelenBatmanAA/scripts/Test-CombinedLivePack.js" $candidate $components
} else {
    & node "$repo/games/HelenBatmanAA/scripts/live-graphics/Test-StagedPack.js" "$candidate/helengamehook"
}
if ($LASTEXITCODE -ne 0) { throw 'Graphics candidate verification failed.' }
$binaries="$output/game/Binaries"
$helen="$binaries/helengamehook"
New-Item -ItemType Directory -Path $binaries | Out-Null
foreach ($name in @('HelenRealRuntimeBootstrapHost.exe','HelenGameHook.dll','dinput8.dll')) { Copy-Item -LiteralPath "$hostBuild/Release/$name" -Destination "$binaries/$name" }
$hostImage="$binaries/HelenRealRuntimeBootstrapHost.exe"
$console="$repo/games/HelenBatmanAA/scripts/Invoke-BatmanConsoleTool.ps1"
& $console -FilePath $hostImage -Arguments @('--describe-graphics',"$repo/games/HelenBatmanAA/scripts/live-graphics","$output/recipe")
$sourceRoot="$candidate/helengamehook"
$recipePrefix='packs/batman-aa-live-graphics/builds/steam-goty-1.0/recipes/'
foreach ($file in Get-ChildItem -LiteralPath $sourceRoot -Recurse -File) {
    if ($file.Attributes -band [IO.FileAttributes]::ReparsePoint) { throw 'Fixture inputs must not be reparse points.' }
    $relative=$file.FullName.Substring($sourceRoot.Length+1).Replace('\','/')
    if ($relative.StartsWith($recipePrefix,[StringComparison]::Ordinal)) { continue }
    $destination=Join-Path $helen $relative
    New-Item -ItemType Directory -Path ([IO.Path]::GetDirectoryName($destination)) -Force | Out-Null
    Copy-Item -LiteralPath $file.FullName -Destination $destination
}
$pack="$helen/packs/batman-aa-live-graphics"
$build="$pack/builds/steam-goty-1.0"
New-Item -ItemType Directory -Path "$build/recipes" | Out-Null
Copy-Item -LiteralPath "$output/recipe" -Destination "$build/recipes/graphics.apply" -Recurse
$manifest=Get-Content -LiteralPath "$pack/pack.json" -Raw | ConvertFrom-Json
$manifest.targets[0].executables=@('HelenRealRuntimeBootstrapHost.exe')
[IO.File]::WriteAllText("$pack/pack.json",($manifest | ConvertTo-Json -Depth 16))
$buildManifest=Get-Content -LiteralPath "$build/build.json" -Raw | ConvertFrom-Json
$buildManifest.executable='HelenRealRuntimeBootstrapHost.exe'
$buildManifest.match.fileSize=(Get-Item -LiteralPath $hostImage).Length
$buildManifest.match.sha256=(Get-FileHash -LiteralPath $hostImage).Hash
$buildManifest.fileWriteRoutes[0].root='game'
$buildManifest.fileWriteRoutes[0].path='Config/Engine.ini'
[IO.File]::WriteAllText("$build/build.json",($buildManifest | ConvertTo-Json -Depth 16))
$exports=& 'C:/Program Files/Microsoft Visual Studio/18/Community/VC/Tools/MSVC/14.51.36231/bin/Hostx64/x86/dumpbin.exe' /exports $hostImage
if ($LASTEXITCODE -ne 0) { throw 'Cannot inspect fixture menu export.' }
$menu=@($exports | Where-Object { $_ -match '^\s+\d+\s+[0-9A-F]+\s+([0-9A-F]{8})\s+HelenMenuCallProbe\s*$' })
if ($menu.Count -ne 1) { throw 'Require one fixture-owned menu site.' }
$null=$menu[0] -match '^\s+\d+\s+[0-9A-F]+\s+([0-9A-F]{8})\s+'
$hooks=Get-Content -LiteralPath "$build/hooks.json" -Raw | ConvertFrom-Json
if ($hooks.hooks.Count -ne 1) { throw 'Require the sole shared graphics menu hook.' }
$hooks.hooks[0].module='HelenRealRuntimeBootstrapHost.exe'; $hooks.hooks[0].rva='0x'+$Matches[1]
[IO.File]::WriteAllText("$build/hooks.json",($hooks | ConvertTo-Json -Depth 16))
if (-not $Combined) { [IO.File]::WriteAllText("$helen/config/packs.json",'{"enabledPacksByExecutable":{"HelenRealRuntimeBootstrapHost.exe":["batman-aa-live-graphics"]}}') }
New-Item -ItemType Directory -Path "$output/game/Config" | Out-Null
$original="$output/game/Config/Engine.ini"
$before="[SystemSettings]`nFullscreen=False`nUseVsync=False`nMaxMultisamples=1`nBloom=False`nDynamicShadows=False`nMotionBlur=False`nDistortion=False`nFogVolumes=False`nDisableSphericalHarmonicLights=True`nAmbientOcclusion=False`nStereo=False`nResX=64`nResY=64`nDetailMode=0`nDirectionalLightmaps=True`n[Engine.Engine]`nPhysXLevel=1`n"
[IO.File]::WriteAllText($original,$before)
if ($Combined) { & "$PSScriptRoot/Prepare-NormalCompanions.ps1" -HelenRoot $helen -HostImage $hostImage -MenuRva $hooks.hooks[0].rva }
$profilePath="$helen/config/live-profiles/batman.graphics.live.json"
$profile=Get-Content -LiteralPath $profilePath -Raw | ConvertFrom-Json
$profile.containerName='HelenHook.Script.'+[Guid]::NewGuid().ToString('N')
[IO.File]::WriteAllText($profilePath,($profile | ConvertTo-Json -Depth 16))
$worker="$helen/script-runtime/HelenLiveWorker.exe"
$workerHash=(Get-FileHash -LiteralPath $worker).Hash
if ($workerHash -ine $profile.workerSha256) { throw 'Staged worker differs from the candidate approval.' }
$originalAcl=(Get-Acl -LiteralPath $worker).Sddl
$handler="$pack/scripts/handler.js"
$handlerHash=(Get-FileHash -LiteralPath $handler).Hash
$subtitleHash=if ($Combined) { (Get-FileHash -LiteralPath "$helen/packs/batman-aa-live-subtitles/scripts/handler.js").Hash } else { $null }
$installed=$false; $subtitleInstalled=$false; $cleanup=$false; $failure=$null; $process=$null; $started=$false
. "$repo/tools/ConsoleProcessPolicy.ps1"
$previousMode=[HelenConsoleProcessPolicy]::SetErrorMode(0x8003)
try {
    & "$repo/tools/HelenScriptRuntime/Set-StartupScriptInstallation.ps1" -HelenRoot $helen -ProfileId batman.graphics.live -Kind Live -Action Install
    $installed=$true
    if ($Combined) {
        & "$repo/tools/HelenScriptRuntime/Set-StartupScriptInstallation.ps1" -HelenRoot $helen -ProfileId batman.subtitle.live -Kind Live -Action Install
        $subtitleInstalled=$true
    }
    $start=[Diagnostics.ProcessStartInfo]::new($hostImage)
    $start.UseShellExecute=$false; $start.CreateNoWindow=$true; $start.RedirectStandardOutput=$true; $start.RedirectStandardError=$true
    $start.Arguments=if ($Fullscreen) { '--fullscreen-success' } elseif ($Combined) { '--combined-success' } else { '--graphics-success' }
    $process=[Diagnostics.Process]::new(); $process.StartInfo=$start
    if (-not $process.Start()) { throw 'Normal graphics host did not start.' }
    $started=$true; $stdout=$process.StandardOutput.ReadToEndAsync(); $stderr=$process.StandardError.ReadToEndAsync()
    if (-not $process.WaitForExit(20000)) { throw 'Normal graphics host exceeded its deadline.' }
    if (-not [Threading.Tasks.Task]::WaitAll([Threading.Tasks.Task[]]@($stdout,$stderr),5000)) { throw 'Normal graphics output capture timed out.' }
    [IO.File]::WriteAllText("$output/stdout.json",$stdout.Result); [IO.File]::WriteAllText("$output/stderr.txt",$stderr.Result)
    if ($process.ExitCode -ne 0 -or $stderr.Result.Length -ne 0) { throw 'Normal graphics application failed; inspect captured output.' }
    $result=$stdout.Result | ConvertFrom-Json
    $expectedSuite=if ($Fullscreen) { 'NormalFullscreenApply' } elseif ($Combined) { 'NormalCombinedApply' } else { 'NormalGraphicsApply' }
    $expectedExchanges=if ($Fullscreen) { 2 } elseif ($Combined) { 55 } else { 24 }
    if ($result.suite -cne $expectedSuite -or $result.outcome -cne 'Pass' -or $result.exchanges -ne $expectedExchanges) { throw 'Missing full graphics apply/restore evidence.' }
    if ([IO.File]::ReadAllText($original) -cne $before) { throw 'Normal graphics changed the physical original INI.' }
    if ($Combined) {
        if ((Get-FileHash -LiteralPath "$helen/packs/batman-aa-live-subtitles/scripts/handler.js").Hash -cne $subtitleHash -or
            [IO.File]::ReadAllText("$output/game/Config/SubtitleFallback.ini") -cne "[Engine.HUD]`nConsoleFontSize=6`n" -or
            -not [IO.File]::ReadAllText("$output/game/Config/Subtitle.ini").Contains('Other=keep')) { throw 'Combined subtitle changed unrelated bytes or source.' }
        foreach ($movie in @('baa_logo_run_v5_h264.bik','Legal.bik','Legalus.bik','nvidia.bik','utlogo.bik')) {
            if ([IO.File]::ReadAllText("$output/game/BmGame/Movies/$movie") -cne 'fixture movie exists physically') { throw 'Skip pack changed physical movie bytes.' }
        }
    }
} catch { $failure=$_.ToString() }
finally {
    try {
        if ($started -and -not $process.HasExited) { $process.Kill(); if (-not $process.WaitForExit(5000)) { throw 'Owned normal graphics host remains alive.' } }
        if ($subtitleInstalled) {
            & "$repo/tools/HelenScriptRuntime/Set-StartupScriptInstallation.ps1" -HelenRoot $helen -ProfileId batman.subtitle.live -Kind Live -Action Remove
        }
        if ($installed) {
            & "$repo/tools/HelenScriptRuntime/Set-StartupScriptInstallation.ps1" -HelenRoot $helen -ProfileId batman.graphics.live -Kind Live -Action Remove
        }
        if ((Get-Acl -LiteralPath $worker).Sddl -cne $originalAcl -or (Get-FileHash -LiteralPath $worker).Hash -cne $workerHash -or
            (Get-FileHash -LiteralPath $handler).Hash -cne $handlerHash) { throw 'Fixture cleanup changed worker ACL or candidate executable/source bytes.' }
        $cleanup=$true
    } catch { $failure=([string]$failure)+"`nCLEANUP_FAILURE: "+$_.ToString() }
    finally { if ($null -ne $process) { $process.Dispose() }; [void][HelenConsoleProcessPolicy]::SetErrorMode($previousMode) }
}
$report=@{outcome=$(if ($failure) {'Fail'} else {'Pass'});cleanup=$cleanup;failure=$failure;workerSha256=$workerHash;handlerSha256=$handlerHash;
    combined=[bool]$Combined;fullscreen=[bool]$Fullscreen;subtitleHandlerSha256=$subtitleHash;
    runtimeSha256=(Get-FileHash -LiteralPath "$binaries/HelenGameHook.dll").Hash;hostSha256=(Get-FileHash -LiteralPath $hostImage).Hash;
    scope='Unchanged Batman handler, twelve settings apply/restore through normal DLL and inline menu; real hidden windowed backbuffer and presentation readback; no fullscreen or visual AA claim; no game installation'}
if ($Combined) { $report.scope+='; all six subtitle states with unchanged scale blob and persistent INI; five missing movie opens and unrelated movie allowed; graphics repeated after subtitles' }
if ($Fullscreen) { $report.scope='Unchanged graphics handler through normal DLL: advertised desktop-sized exclusive fullscreen and windowed restoration; real swap-chain/backbuffer readback, raw settings, original INI unchanged, desktop dimensions/format/refresh restored; no Batman launch or installation' }
[IO.File]::WriteAllText("$output/report.json",($report | ConvertTo-Json)); $report | ConvertTo-Json
if ($failure) { throw $failure }
