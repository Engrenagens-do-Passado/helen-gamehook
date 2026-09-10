param([Parameter(Mandatory=$true)][string[]]$Arguments)
$ErrorActionPreference='Stop'
$repo=[IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..\..'))
$build=Join-Path $repo 'output\discovery-cli'
. "$repo\tools\ConsoleProcessPolicy.ps1"
$previous=[HelenConsoleProcessPolicy]::SetErrorMode(0x8003)
$savedHome=$env:DOTNET_CLI_HOME
$savedTelemetry=$env:DOTNET_CLI_TELEMETRY_OPTOUT
$savedFirst=$env:DOTNET_SKIP_FIRST_TIME_EXPERIENCE
$savedCertificate=$env:DOTNET_GENERATE_ASPNET_CERTIFICATE
$savedToolsPath=$env:DOTNET_ADD_GLOBAL_TOOLS_TO_PATH
try {
    $env:DOTNET_CLI_HOME=Join-Path $repo 'output\dotnet-discovery-home'
    $env:DOTNET_CLI_TELEMETRY_OPTOUT='1'
    $env:DOTNET_SKIP_FIRST_TIME_EXPERIENCE='1'
    $env:DOTNET_GENERATE_ASPNET_CERTIFICATE='false'
    $env:DOTNET_ADD_GLOBAL_TOOLS_TO_PATH='false'
    $dotnet=(Get-Command dotnet.exe -ErrorAction Stop).Source
    & $dotnet build "$PSScriptRoot\HelenHook.Discovery.csproj" -c Release --artifacts-path $build --disable-build-servers -p:NuGetAudit=false | Out-Host
    if ($LASTEXITCODE -ne 0) { throw 'Discovery build failed.' }
    & $dotnet "$build\bin\HelenHook.Discovery\release\HelenHook.Discovery.dll" @Arguments
    if ($LASTEXITCODE -ne 0) { throw "Discovery failed with exit code $LASTEXITCODE." }
} finally {
    [void][HelenConsoleProcessPolicy]::SetErrorMode($previous)
    $env:DOTNET_CLI_HOME=$savedHome
    $env:DOTNET_CLI_TELEMETRY_OPTOUT=$savedTelemetry
    $env:DOTNET_SKIP_FIRST_TIME_EXPERIENCE=$savedFirst
    $env:DOTNET_GENERATE_ASPNET_CERTIFICATE=$savedCertificate
    $env:DOTNET_ADD_GLOBAL_TOOLS_TO_PATH=$savedToolsPath
}
