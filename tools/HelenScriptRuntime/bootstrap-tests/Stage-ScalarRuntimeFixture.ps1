param(
    [Parameter(Mandatory=$true)][string]$OutputRoot,
    [Parameter(Mandatory=$true)][string]$BootstrapBuildRoot,
    [Parameter(Mandatory=$true)][string]$WorkerBuildRoot,
    [Parameter(Mandatory=$true)][string]$HandlerPath
)
# Stages a real-runtime hook fixture without launching a game or modifying LPAC identities/ACLs.
$ErrorActionPreference='Stop'
$repo=[IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..\..\..'))
$output=[IO.Path]::GetFullPath($OutputRoot)
if (-not $output.StartsWith($repo+'\output\',[StringComparison]::OrdinalIgnoreCase) -or (Test-Path -LiteralPath $output)) {
    throw 'Use a fresh repository output directory.'
}
$pack="$output\helengamehook\packs\scalar-fixture"
$build="$pack\builds\test"
New-Item -ItemType Directory -Path "$build\assets","$pack\scripts","$output\helengamehook\config\startup-profiles","$output\helengamehook\script-runtime" | Out-Null
foreach ($name in @('HelenRealRuntimeBootstrapHost.exe','HelenGameHook.dll','dinput8.dll')) {
    Copy-Item -LiteralPath "$BootstrapBuildRoot\Release\$name" -Destination "$output\$name"
}
Copy-Item -LiteralPath "$WorkerBuildRoot\scalar\Release\HelenSandboxWorker.exe" -Destination "$output\helengamehook\script-runtime\worker.exe"
Copy-Item -LiteralPath $HandlerPath -Destination "$pack\scripts\handler.js"
$hostPath="$output\HelenRealRuntimeBootstrapHost.exe"
$exports=& 'C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.51.36231\bin\Hostx64\x86\dumpbin.exe' /exports $hostPath
if ($LASTEXITCODE -ne 0) { throw 'Cannot inspect fixture exports.' }
$exportLine=@($exports | Where-Object { $_ -match '^\s+\d+\s+[0-9A-F]+\s+([0-9A-F]{8})\s+_?HelenScriptScaleProbe\s*$' })
if ($exportLine.Count -ne 1) { throw 'Expected exactly one scale probe export.' }
$null=$exportLine[0] -match '^\s+\d+\s+[0-9A-F]+\s+([0-9A-F]{8})\s+'
$rva='0x'+$Matches[1]
$packDocument=@{schemaVersion=1;id='scalar-fixture';name='Real runtime scalar fixture';targets=@(@{executables=@('HelenRealRuntimeBootstrapHost.exe')});builds=@('test');config=@(@{key='ui.subtitleSize';type='int';defaultValue=3})}
$buildDocument=@{id='test';executable='HelenRealRuntimeBootstrapHost.exe';match=@{fileSize=(Get-Item -LiteralPath $hostPath).Length;sha256=(Get-FileHash -LiteralPath $hostPath).Hash};startupScripts=@('fixture-subtitle-startup')}
$hooks=@{runtimeSlots=@(@{id='subtitle.scale';type='float32';initialValue=1.5});hooks=@(@{id='scalarProbe';module='HelenRealRuntimeBootstrapHost.exe';rva=$rva;expectedBytes='D9E8C39090';action='inline-jump-to-pack-blob';overwriteLength=5;resumeOffsetFromTarget=5;blob=@{assetPath='assets/probe.bin';entryOffset=0;relocations=@(@{offset=2;encoding='abs32';source=@{kind='runtime-slot';slot='subtitle.scale'}})}})}
$profile=@{schemaVersion=1;id='fixture-subtitle-startup';packId='scalar-fixture';buildId='test';inputConfigKey='ui.subtitleSize';runtimeSlot='subtitle.scale';minimum=1;maximum=8;source='scripts/handler.js';worker='script-runtime/worker.exe';workerSha256=(Get-FileHash -LiteralPath "$output\helengamehook\script-runtime\worker.exe").Hash;containerName=('HelenHook.Script.'+[Guid]::NewGuid().ToString('N'))}
[IO.File]::WriteAllText("$pack\pack.json",($packDocument | ConvertTo-Json -Depth 10))
[IO.File]::WriteAllText("$build\build.json",($buildDocument | ConvertTo-Json -Depth 10))
[IO.File]::WriteAllText("$build\hooks.json",($hooks | ConvertTo-Json -Depth 10))
[IO.File]::WriteAllBytes("$build\assets\probe.bin",[byte[]]@(0xD9,0x05,0,0,0,0,0xC3))
[IO.File]::WriteAllText("$output\helengamehook\config\startup-profiles\fixture-subtitle-startup.json",($profile | ConvertTo-Json -Depth 10))
Write-Output $output
