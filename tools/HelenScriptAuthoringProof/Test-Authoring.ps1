param([Parameter(Mandatory=$true)][string]$OutputRoot)
$ErrorActionPreference='Stop'
$repo=[IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..\..'))
$output=[IO.Path]::GetFullPath($OutputRoot)
if (-not $output.StartsWith($repo+'\output\',[StringComparison]::OrdinalIgnoreCase) -or (Test-Path -LiteralPath $output)) { throw 'Use a fresh repository output directory.' }
& "$PSScriptRoot\Build-FixturePack.ps1" -OutputRoot "$output\valid"
$manifest=Get-Content -LiteralPath "$output\valid\manifest.json" -Raw | ConvertFrom-Json
if ($manifest.sha256 -cne (Get-FileHash -LiteralPath "$output\valid\handler.js").Hash.ToLowerInvariant()) { throw 'Emitted manifest digest mismatch.' }
$compiler=Join-Path $PSScriptRoot 'node_modules\typescript\lib\tsc.js'
. "$repo\tools\ConsoleProcessPolicy.ps1"
$previousErrorMode=[HelenConsoleProcessPolicy]::SetErrorMode(0x8003)
try {
    $diagnostics=& (Get-Command node.exe -ErrorAction Stop).Source $compiler --project "$PSScriptRoot\tsconfig.invalid.json" --outDir "$output\invalid" --pretty false 2>&1
    $exitCode=$LASTEXITCODE
} finally { [void][HelenConsoleProcessPolicy]::SetErrorMode($previousErrorMode) }
$text=$diagnostics -join "`n"
[IO.File]::WriteAllText("$output\invalid-diagnostics.txt",$text)
if ($exitCode -eq 0 -or $text -notmatch 'TS2554' -or $text -notmatch 'TS2304' -or $text -notmatch 'TS2591' -or $text -notmatch 'TS2540' -or $text -notmatch 'TS2345' -or $text -notmatch 'TS2322') { throw 'Invalid fixture did not produce the expected type diagnostics.' }
if (Test-Path -LiteralPath "$output\invalid\invalid-handler.js") { throw 'Compiler emitted a script after type errors.' }
Write-Output '{"suite":"TypeScriptAuthoring","outcome":"Pass"}'
