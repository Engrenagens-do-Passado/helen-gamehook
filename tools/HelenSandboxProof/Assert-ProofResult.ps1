function Get-ProofRunOutcome {
    <# .SYNOPSIS Validates the final runner report rather than inferring success from partial native output. #>
    param($Report,[int]$ExitCode,[string]$ExpectedSuite)
    if ($Report -isnot [pscustomobject] -or (@($Report.PSObject.Properties.Name | Sort-Object) -join ',') -cne 'outcome,suite,verified' -or
        $Report.suite -cne $ExpectedSuite -or $Report.verified -isnot [bool] -or -not $Report.verified) { throw 'Missing or failed final runner verification' }
    if (($ExitCode -eq 0 -and $Report.outcome -ceq 'Pass') -or
        ($ExitCode -eq 2 -and $ExpectedSuite -cin @('Hostile','PreparedNetwork') -and $Report.outcome -ceq 'Blocked')) { return $Report.outcome }
    throw 'Final runner exit and outcome disagree'
}
function Assert-ProofResult {
    <#
    .SYNOPSIS
    Rejects nonzero exits, any error output and missing or non-passing JSON reports.
    .DESCRIPTION
    A cleanup warning is a failure even when the native entry point returned zero.
    Every nonempty line must be a JSON object reporting the requested suite and Pass.
    #>
    param([int]$ExitCode,[AllowEmptyString()][string]$OutputText,[AllowEmptyString()][string]$ErrorText,[string]$ExpectedSuite,[switch]$AllowBlocked)
    $blocked=$AllowBlocked -and $ExpectedSuite -cin @('Hostile','PreparedNetwork') -and $ExitCode -eq 2
    if ($ExitCode -ne 0 -and -not $blocked) { throw "Fixture exited with $ExitCode : $ErrorText" }
    if (-not [string]::IsNullOrEmpty($ErrorText)) { throw "Fixture emitted errors or cleanup warnings: $ErrorText" }
    $lines=@($OutputText -split '\r?\n' | Where-Object { -not [string]::IsNullOrWhiteSpace($_) })
    if ($lines.Count -eq 0) { throw 'Fixture produced no results' }
    foreach ($line in $lines) {
        $result=$line | ConvertFrom-Json -ErrorAction Stop
        if ($result -is [array] -or $result.suite -cne $ExpectedSuite -or ($result.outcome -cne 'Pass' -and -not ($blocked -and $result.scenario -ceq 'network' -and $result.outcome -ceq 'Blocked'))) { throw 'Missing or unexpected passing suite result' }
    }
    if ($ExpectedSuite -cnotin @('Protocol','Launch','Bridge','Hostile','PreparedNetwork')) { throw 'Unknown proof suite' }
    if ($ExpectedSuite -cnotin @('Hostile','PreparedNetwork')) {
        if ($lines.Count -ne 1 -or (@($result.PSObject.Properties.Name | Sort-Object) -join ',') -cne 'outcome,suite') { throw 'Duplicate or unexpected suite result schema' }
    } else {
        $expected=@{'network'=10013}
        if ($ExpectedSuite -ceq 'Hostile') {
            $expected+=@{'file-read'=5;'file-write'=5;'process-read'=5;'process-write'=5;'process-duplicate'=5;'child'=367;'memory'=1455;'pipe-open'=5}
        }
        foreach ($scenario in @('native-socket','native-socket-ipv-six','native-socket-udp','native-socket-udp-six')) { $expected[$scenario]=5 }
        if ($blocked) { $expected['network']=10107 }
        $seen=[Collections.Generic.HashSet[string]]::new([StringComparer]::Ordinal)
        foreach ($line in $lines) {
            $result=$line | ConvertFrom-Json -ErrorAction Stop
            if (-not $result.scenario) {
                if ($blocked -or (@($result.PSObject.Properties.Name | Sort-Object) -join ',') -cne 'outcome,suite' -or -not $seen.Add('summary')) { throw 'Invalid or duplicate hostile summary' }
                continue
            }
            $schema=if ($result.scenario -ceq 'network') { 'outcome,positive_control,scenario,stage,suite,win32' } else { 'outcome,positive_control,scenario,suite,win32' }
            if ((@($result.PSObject.Properties.Name | Sort-Object) -join ',') -cne $schema -or $expected.Keys -cnotcontains $result.scenario -or -not $seen.Add($result.scenario)) { throw 'Unknown, duplicate or malformed hostile scenario' }
            if (($result.positive_control -isnot [int] -and $result.positive_control -isnot [long]) -or $result.positive_control -ne 0 -or
                ($result.win32 -isnot [int] -and $result.win32 -isnot [long]) -or $result.win32 -ne $expected[$result.scenario]) { throw 'Invalid control or denial evidence' }
            if ($result.scenario -ceq 'network') {
                $stage=if ($blocked) { 'WSAStartup' } else { 'connect' }
                $status=if ($blocked) { 'Blocked' } else { 'Pass' }
                if ($result.stage -cne $stage -or $result.outcome -cne $status) { throw 'Invalid network evidence stage or outcome' }
            }
        }
        $required=if ($blocked) { $expected.Count } else { $expected.Count+1 }
        if ($seen.Count -ne $required) { throw 'Missing hostile scenarios or summary' }
    }
    if ($AllowBlocked) { if ($blocked) { 'Blocked' } else { 'Pass' } }
}
