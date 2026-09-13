param(
    [Parameter(Mandatory=$true)][string]$OutputRoot,
    [Parameter(Mandatory=$true)][string]$RuntimeBuildRoot,
    [Parameter(Mandatory=$true)][string]$WorkerBuildRoot
)
# Produces a separate inspectable payload. Never installs into Steam or launches Batman.
$ErrorActionPreference='Stop'
$repo=[IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..\..\..\..'))
$output=[IO.Path]::GetFullPath($OutputRoot)
if (-not $output.StartsWith($repo+'\output\',[StringComparison]::OrdinalIgnoreCase) -or (Test-Path -LiteralPath $output)) {
    throw 'Use a fresh repository output directory.'
}
$binaries="$output\Binaries"
$root="$binaries\helengamehook"
$pack="$root\packs\batman-aa-script-subtitles"
$build="$pack\builds\steam-goty-1.0"
New-Item -ItemType Directory -Path "$build\assets\native","$build\assets\textures","$pack\scripts","$root\config\startup-profiles","$root\script-runtime","$output\setup" | Out-Null
Copy-Item -LiteralPath "$PSScriptRoot\pack\pack.json" -Destination "$pack\pack.json"
foreach ($name in @('build.json','hooks.json','textures.json')) {
    Copy-Item -LiteralPath "$PSScriptRoot\pack\builds\steam-goty-1.0\$name" -Destination "$build\$name"
}
$legacy="$repo\games\HelenBatmanAA\helengamehook\packs\batman-aa-subtitles\builds\steam-goty-1.0\assets"
# Deliberately reuse only the reviewed native recipe and font texture, not old commands, observers, bindings or DLLs.
Copy-Item -LiteralPath "$legacy\native\batman-global-text-scale.bin" -Destination "$build\assets\native\batman-global-text-scale.bin"
Copy-Item -LiteralPath "$legacy\textures\subtitle_scaled.dds" -Destination "$build\assets\textures\subtitle_scaled.dds"
& node "$repo\tools\HelenScriptAuthoringProof\node_modules\typescript\bin\tsc" -p "$PSScriptRoot\tsconfig.json" --outDir "$pack\scripts"
if ($LASTEXITCODE -ne 0) { throw 'Batman TypeScript compilation failed.' }
foreach ($name in @('HelenGameHook.dll','dinput8.dll')) {
    Copy-Item -LiteralPath "$RuntimeBuildRoot\$name" -Destination "$binaries\$name"
}
Copy-Item -LiteralPath "$WorkerBuildRoot\scalar\Release\HelenSandboxWorker.exe" -Destination "$root\script-runtime\worker.exe"
foreach ($name in @('Set-StartupScriptInstallation.ps1','StartupScriptSetupNative.cs')) {
    Copy-Item -LiteralPath "$repo\tools\HelenScriptRuntime\$name" -Destination "$output\setup\$name"
}
$profile=@{schemaVersion=1;id='batman-aa-subtitle-startup';packId='batman-aa-script-subtitles';buildId='steam-goty-1.0';inputConfigKey='ui.subtitleSize';runtimeSlot='subtitle.scale';minimum=1;maximum=8;source='scripts/handler.js';worker='script-runtime/worker.exe';workerSha256=(Get-FileHash -LiteralPath "$root\script-runtime\worker.exe").Hash;containerName=('HelenHook.Script.'+[Guid]::NewGuid().ToString('N'))}
[IO.File]::WriteAllText("$root\config\startup-profiles\batman-aa-subtitle-startup.json",($profile | ConvertTo-Json))
Copy-Item -LiteralPath "$PSScriptRoot\PACKAGE-README.md" -Destination "$output\README.md"
$entries=@(Get-ChildItem -LiteralPath $output -Recurse -File | ForEach-Object {
    [ordered]@{path=$_.FullName.Substring($output.Length+1).Replace('\','/');size=$_.Length;sha256=(Get-FileHash -LiteralPath $_.FullName).Hash}
})
$manifest=[ordered]@{schemaVersion=1;scope='Experimental startup-only Batman subtitles; local build inventory, not publisher attestation';files=$entries}
[IO.File]::WriteAllText("$output\payload-inventory.json",($manifest | ConvertTo-Json -Depth 6))
Write-Output $output
