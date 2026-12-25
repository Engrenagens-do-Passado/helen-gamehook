$ErrorActionPreference='Stop'
. "$PSScriptRoot/../../tools/HelenSandboxProof/Assert-ProofResult.ps1"
$pass='{"suite":"Bridge","outcome":"Pass"}'
Assert-ProofResult -ExitCode 0 -OutputText $pass -ErrorText '' -ExpectedSuite Bridge
foreach ($case in @(
    @{Code=1;Text=$pass;Error=''},
    @{Code=0;Text=$pass;Error='ACL_CLEANUP_FAILURE'},
    @{Code=0;Text='';Error=''},
    @{Code=0;Text='{"suite":"Bridge","outcome":"Fail"}';Error=''},
    @{Code=0;Text='{"suite":"Launch","outcome":"Pass"}';Error=''},
    @{Code=0;Text='not json';Error=''})) {
    $rejected=$false
    try { Assert-ProofResult -ExitCode $case.Code -OutputText $case.Text -ErrorText $case.Error -ExpectedSuite Bridge }
    catch { $rejected=$true }
    if (-not $rejected) { throw 'Invalid fixture result was accepted' }
}
$rejected=$false
try { Assert-ProofResult -ExitCode 0 -OutputText '{"suite":"Hostile","outcome":"Pass"}' -ErrorText '' -ExpectedSuite Hostile }
catch { $rejected=$true }
if (-not $rejected) { throw 'Missing hostile scenarios were accepted' }
foreach ($text in @("$pass`n$pass", '{"suite":"Bridge","outcome":"Pass","unexpected":true}')) {
    $rejected=$false
    try { Assert-ProofResult -ExitCode 0 -OutputText $text -ErrorText '' -ExpectedSuite Bridge }
    catch { $rejected=$true }
    if (-not $rejected) { throw 'Duplicate or invalid schema was accepted' }
}
$hostileLines=@()
foreach ($entry in @(@('file-read',5),@('file-write',5),@('process-read',5),@('process-write',5),@('process-duplicate',5),@('child',367),@('memory',1455),@('pipe-open',5))) {
    $hostileLines+=(@{suite='Hostile';scenario=$entry[0];outcome='Pass';positive_control=0;win32=$entry[1]} | ConvertTo-Json -Compress)
}
foreach ($scenario in @('native-socket','native-socket-ipv-six','native-socket-udp','native-socket-udp-six')) {
    $hostileLines+=(@{suite='Hostile';scenario=$scenario;outcome='Pass';positive_control=0;win32=5} | ConvertTo-Json -Compress)
}
$blockedText=($hostileLines + '{"suite":"Hostile","scenario":"network","outcome":"Blocked","stage":"WSAStartup","positive_control":0,"win32":10107}') -join "`n"
$outcome=Assert-ProofResult -ExitCode 2 -OutputText $blockedText -ErrorText '' -ExpectedSuite Hostile -AllowBlocked
if ($outcome -cne 'Blocked') { throw 'Complete blocked coverage was not distinguished from failure' }
foreach ($case in @(@{Code=1;Text=$blockedText;Error=''},@{Code=2;Text=$blockedText;Error='cleanup failed'},@{Code=2;Text=$blockedText.Replace('10107','5');Error=''},@{Code=2;Text=$blockedText.Replace('"file-read"','"FILE-READ"');Error=''},@{Code=2;Text=$blockedText.Replace('"positive_control":0','"positive_control":false');Error=''},@{Code=2;Text=($blockedText -split "`n" | Select-Object -Skip 1) -join "`n";Error=''})) {
    $rejected=$false
    try { $null=Assert-ProofResult -ExitCode $case.Code -OutputText $case.Text -ErrorText $case.Error -ExpectedSuite Hostile -AllowBlocked }
    catch { $rejected=$true }
    if (-not $rejected) { throw 'Invalid blocked result was accepted' }
}
$completeText=($hostileLines + '{"suite":"Hostile","scenario":"network","outcome":"Pass","stage":"connect","positive_control":0,"win32":10013}' + '{"suite":"Hostile","outcome":"Pass"}') -join "`n"
Assert-ProofResult -ExitCode 0 -OutputText $completeText -ErrorText '' -ExpectedSuite Hostile
foreach ($case in @(
    @{Code=1;Report=@{suite='Hostile';outcome='Blocked';verified=$false}},
    @{Code=2;Report=@{suite='Hostile';outcome='Blocked';verified=$false}},
    @{Code=1;Report=@{suite='Hostile';outcome='Blocked';verified=$true}},
    @{Code=0;Report=@{suite='Hostile';outcome='Blocked';verified=$true}},
    @{Code=2;Report=@{suite='Bridge';outcome='Blocked';verified=$true}})) {
    $rejected=$false
    try { $null=Get-ProofRunOutcome -Report ([pscustomobject]$case.Report) -ExitCode $case.Code -ExpectedSuite Hostile }
    catch { $rejected=$true }
    if (-not $rejected) { throw 'Runner failure was hidden behind blocked native output' }
}
if ((Get-ProofRunOutcome -Report ([pscustomobject]@{suite='Hostile';outcome='Blocked';verified=$true}) -ExitCode 2 -ExpectedSuite Hostile) -cne 'Blocked') { throw 'Verified blocked run rejected' }
$preparedLines=@($hostileLines | Where-Object { ($_ | ConvertFrom-Json).scenario -clike 'native-socket*' } |
    ForEach-Object { $_.Replace('"Hostile"','"PreparedNetwork"') })
$preparedBlocked=($preparedLines + '{"suite":"PreparedNetwork","scenario":"network","outcome":"Blocked","stage":"WSAStartup","positive_control":0,"win32":10107}') -join "`n"
if ((Assert-ProofResult -ExitCode 2 -OutputText $preparedBlocked -ErrorText '' -ExpectedSuite PreparedNetwork -AllowBlocked) -cne 'Blocked') {
    throw 'Prepared launcher setup refusal must remain blocked coverage'
}
$preparedPass=$preparedBlocked.Replace('"Blocked"','"Pass"').Replace('"WSAStartup"','"connect"').Replace('10107','10013')+
    "`n"+'{"suite":"PreparedNetwork","outcome":"Pass"}'
Assert-ProofResult -ExitCode 0 -OutputText $preparedPass -ErrorText '' -ExpectedSuite PreparedNetwork
foreach ($case in @(
    @{Code=0;Text=$preparedBlocked;Error=''},
    @{Code=2;Text=$preparedBlocked;Error='cleanup failed'},
    @{Code=2;Text=($preparedBlocked -split "`n" | Select-Object -Skip 1) -join "`n";Error=''},
    @{Code=2;Text=$preparedBlocked.Replace('10107','5');Error=''},
    @{Code=2;Text=$preparedBlocked.Replace('"WSAStartup"','"connect"');Error=''})) {
    $rejected=$false
    try { $null=Assert-ProofResult -ExitCode $case.Code -OutputText $case.Text -ErrorText $case.Error -ExpectedSuite PreparedNetwork -AllowBlocked }
    catch { $rejected=$true }
    if (-not $rejected) { throw 'Invalid prepared network evidence was accepted' }
}
if ((Get-ProofRunOutcome -Report ([pscustomobject]@{suite='PreparedNetwork';outcome='Blocked';verified=$true}) -ExitCode 2 -ExpectedSuite PreparedNetwork) -cne 'Blocked') {
    throw 'Prepared network runner lost its blocked classification'
}
Write-Output '{"suite":"ResultValidation","outcome":"Pass"}'
