param([Parameter(Mandatory=$true)][string]$HelenRoot,[Parameter(Mandatory=$true)][string]$HostImage,[Parameter(Mandatory=$true)][string]$MenuRva)
<# .SYNOPSIS Adapts only fixture identities and paths for the staged subtitle/skip packs, preserving scripts, blobs and resource declarations. #>
$ErrorActionPreference='Stop'
$game=[IO.Path]::GetFullPath((Join-Path $HelenRoot '../..'))
$imageName=[IO.Path]::GetFileName($HostImage)
$fingerprint=(Get-FileHash -LiteralPath $HostImage).Hash
foreach ($id in @('batman-aa-live-subtitles','batman-aa-skip-videos')) {
    $pack="$HelenRoot/packs/$id"
    $manifest=Get-Content -LiteralPath "$pack/pack.json" -Raw | ConvertFrom-Json
    $manifest.targets[0].executables=@($imageName)
    [IO.File]::WriteAllText("$pack/pack.json",($manifest | ConvertTo-Json -Depth 16))
    $buildPath="$pack/builds/steam-goty-1.0/build.json"
    $build=Get-Content -LiteralPath $buildPath -Raw | ConvertFrom-Json
    $build.executable=$imageName; $build.match.fileSize=(Get-Item -LiteralPath $HostImage).Length; $build.match.sha256=$fingerprint
    if ($id -eq 'batman-aa-live-subtitles') {
        $build.persistentIniSettings[0].root='game'
        $build.persistentIniSettings[0].paths=@('Config/Subtitle.ini','Config/SubtitleFallback.ini')
    } else {
        foreach ($relative in $build.missingPaths) {
            $path=Join-Path $game $relative
            New-Item -ItemType Directory -Path ([IO.Path]::GetDirectoryName($path)) -Force | Out-Null
            [IO.File]::WriteAllText($path,'fixture movie exists physically')
        }
    }
    [IO.File]::WriteAllText($buildPath,($build | ConvertTo-Json -Depth 16))
}
$exports=& 'C:/Program Files/Microsoft Visual Studio/18/Community/VC/Tools/MSVC/14.51.36231/bin/Hostx64/x86/dumpbin.exe' /exports $HostImage
[IO.File]::WriteAllText("$game/BmGame/Movies/unrelated.bik",'unrelated fixture movie')
if ($LASTEXITCODE -ne 0) { throw 'Cannot inspect subtitle fixture export.' }
$site=@($exports | Where-Object { $_ -match '^\s+\d+\s+[0-9A-F]+\s+([0-9A-F]{8})\s+HelenSubtitleScaleSite\s*$' })
if ($site.Count -ne 1) { throw 'Require one subtitle fixture splice.' }
$null=$site[0] -match '^\s+\d+\s+[0-9A-F]+\s+([0-9A-F]{8})\s+'
$hooksPath="$HelenRoot/packs/batman-aa-live-subtitles/builds/steam-goty-1.0/hooks.json"
$hooks=Get-Content -LiteralPath $hooksPath -Raw | ConvertFrom-Json
if ($hooks.hooks.Count -ne 2 -or $hooks.hooks[0].id -cne 'subtitleTextScaleHook' -or $hooks.hooks[1].id -cne 'batman.menu.shared') { throw 'Unexpected subtitle hook ownership.' }
$hooks.hooks[0].module=$imageName; $hooks.hooks[0].rva='0x'+$Matches[1]
$hooks.hooks[1].module=$imageName; $hooks.hooks[1].rva=$MenuRva
[IO.File]::WriteAllText($hooksPath,($hooks | ConvertTo-Json -Depth 16))
[IO.File]::WriteAllText("$game/Config/Subtitle.ini","[Engine.HUD]`nConsoleFontSize=7`nOther=keep`n")
[IO.File]::WriteAllText("$game/Config/SubtitleFallback.ini","[Engine.HUD]`nConsoleFontSize=6`n")
$profilePath="$HelenRoot/config/live-profiles/batman.subtitle.live.json"
$profile=Get-Content -LiteralPath $profilePath -Raw | ConvertFrom-Json
$profile.containerName='HelenHook.Script.'+[Guid]::NewGuid().ToString('N')
if ($profile.workerSha256 -ine (Get-FileHash -LiteralPath "$HelenRoot/script-runtime/HelenLiveWorker.exe").Hash) { throw 'Combined subtitle worker identity differs.' }
[IO.File]::WriteAllText($profilePath,($profile | ConvertTo-Json -Depth 16))
$selection=Get-Content -LiteralPath "$HelenRoot/config/packs.json" -Raw | ConvertFrom-Json
$selected=@($selection.enabledPacksByExecutable.'ShippingPC-BmGame.exe')
if (($selected -join ',') -cne 'batman-aa-live-graphics,batman-aa-live-subtitles,batman-aa-skip-videos') { throw 'Combined candidate does not select all three packs.' }
$selection.enabledPacksByExecutable.PSObject.Properties.Remove('ShippingPC-BmGame.exe')
$selection.enabledPacksByExecutable | Add-Member -NotePropertyName $imageName -NotePropertyValue $selected
[IO.File]::WriteAllText("$HelenRoot/config/packs.json",($selection | ConvertTo-Json -Depth 8))
