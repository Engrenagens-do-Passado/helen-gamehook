param([Parameter(Mandatory=$true)][string]$OutputRoot)
$ErrorActionPreference='Stop'
$repo=[IO.Path]::GetFullPath((Join-Path $PSScriptRoot '../..'))
$root=[IO.Path]::GetFullPath($OutputRoot)
if (-not $root.StartsWith($repo+'\output\',[StringComparison]::OrdinalIgnoreCase) -or (Test-Path -LiteralPath $root)) { throw 'Use a fresh generated fixture directory' }
Add-Type -TypeDefinition @'
using System.Runtime.InteropServices;
/** Independent cleanup for this deliberately failing supervisor test only. */
public static class ForcedCleanupTest {
    /** Deletes an exact journal-owned test profile; never enumerates or deletes unrelated profiles. */
    [DllImport("userenv.dll",CharSet=CharSet.Unicode)] public static extern int DeleteAppContainerProfile(string name);
}
'@
try {
    & powershell.exe -NoProfile -ExecutionPolicy Bypass -File "$repo/tools/HelenSandboxProof/Test-SandboxProof.ps1" -OutputRoot $root -Suite Launch -WorkerPlatform x64 -FixtureMode CleanupHang -FixtureTimeoutMilliseconds 5000
    if ($LASTEXITCODE -eq 0) { throw 'Hung supervisor was reported as passing' }
    $journal=Join-Path $root 'ownership.log'
    if (-not (Test-Path -LiteralPath $journal)) { throw 'Hang fixture did not reach owned resource creation' }
    $cleanupPath=Join-Path $root 'cleanup.json'
    if (-not (Test-Path -LiteralPath $cleanupPath)) { throw 'Forced supervisor termination skipped external cleanup evidence' }
    $cleanup=Get-Content -LiteralPath $cleanupPath -Raw | ConvertFrom-Json
    if ($cleanup.recovered -ne $true) { throw 'Forced supervisor resources were not recovered' }
    $mappings=@(Get-ChildItem 'HKCU:\Software\Classes\Local Settings\Software\Microsoft\Windows\CurrentVersion\AppContainer\Mappings' | Get-ItemProperty)
    foreach ($line in (Get-Content -LiteralPath $journal)) {
        if ($line -cmatch '^P (HelenHookProof\.[0-9a-f]{32})$' -and $mappings.Moniker -ccontains $Matches[1]) { throw 'External recovery left a journal-owned profile mapping' }
        if ($line -cmatch '^W ([1-9][0-9]*) ([1-9][0-9]*)$') {
            $worker=Get-Process -Id ([int]$Matches[1]) -ErrorAction SilentlyContinue
            if ($worker -and $worker.StartTime.ToUniversalTime().ToFileTimeUtc() -eq [long]$Matches[2]) { throw 'External recovery left a journal-owned worker alive' }
        }
    }
    if ((Get-Acl -LiteralPath "$root/bin/HelenSandboxWorker.exe").Sddl -cne (Get-Content -LiteralPath "$root/original-worker-sddl.txt" -Raw)) { throw 'Forced supervisor termination left changed image permissions' }
} finally {
    # Independent test teardown is required even while the production recovery regression is red.
    $journal=Join-Path $root 'ownership.log'
    if (Test-Path -LiteralPath $journal) {
        foreach ($line in (Get-Content -LiteralPath $journal)) {
            if ($line -cmatch '^P (HelenHookProof\.[0-9a-f]{32})$') {
                $result=[ForcedCleanupTest]::DeleteAppContainerProfile($Matches[1])
                if ($result -ne 0 -and $result -ne -2147024894) { throw "Owned test profile cleanup failed: $result" }
            }
        }
    }
    if (Test-Path -LiteralPath "$root/original-worker-sddl.txt") {
        $acl=[Security.AccessControl.FileSecurity]::new()
        $acl.SetSecurityDescriptorSddlForm((Get-Content -LiteralPath "$root/original-worker-sddl.txt" -Raw),[Security.AccessControl.AccessControlSections]::Access)
        [IO.File]::SetAccessControl("$root/bin/HelenSandboxWorker.exe",$acl)
    }
}
Write-Output '{"suite":"ForcedCleanup","outcome":"Pass"}'
