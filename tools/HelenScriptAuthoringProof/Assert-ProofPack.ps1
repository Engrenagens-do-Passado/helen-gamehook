# @brief Validates the canonical proof manifest and the exact captured source bytes without executing or launching anything.
function Assert-ProofPack {
    param([Parameter(Mandatory=$true)][AllowEmptyString()][string]$ManifestText,
        [Parameter(Mandatory=$true)][AllowEmptyCollection()][byte[]]$SourceBytes)
    if ($ManifestText.Length -eq 0 -or $ManifestText.Length -gt 2048 -or $SourceBytes.Length -eq 0 -or $SourceBytes.Length -gt 4088 -or $SourceBytes -contains 0) {
        throw [IO.InvalidDataException]::new('Proof manifest or source exceeds its fixed contract.')
    }
    try {
        $manifest=$ManifestText | ConvertFrom-Json -ErrorAction Stop
        [void][Text.UTF8Encoding]::new($false,$true).GetString($SourceBytes)
    } catch { throw [IO.InvalidDataException]::new('Proof manifest JSON or source UTF-8 is invalid.', $_.Exception) }
    $names=@($manifest.PSObject.Properties.Name)
    $expected=@('schema','api','entry','sha256','compiler','capabilities')
    if ($names.Count -ne $expected.Count) { throw [IO.InvalidDataException]::new('Unexpected proof manifest fields.') }
    foreach ($name in $names) {
        if ($expected -cnotcontains $name) { throw [IO.InvalidDataException]::new('Unknown proof manifest field.') }
    }
    if ((-not ($manifest.schema -is [int] -or $manifest.schema -is [long])) -or $manifest.schema -ne 1 -or
        $manifest.api -isnot [string] -or $manifest.api -cne 'helen.proof.v1' -or
        $manifest.entry -isnot [string] -or $manifest.entry -cne 'handler.js' -or
        $manifest.compiler -isnot [string] -or $manifest.compiler -cne 'typescript@6.0.3' -or
        $manifest.sha256 -isnot [string] -or $manifest.sha256 -cnotmatch '\A[0-9a-f]{64}\z' -or
        $manifest.capabilities -isnot [Array] -or $manifest.capabilities.Count -ne 1 -or
        $manifest.capabilities[0] -isnot [string] -or $manifest.capabilities[0] -cne 'fixture.readSnapshot') {
        throw [IO.InvalidDataException]::new('Proof manifest identity, entry, or capabilities are unsupported.')
    }
    $hash=[Security.Cryptography.SHA256]::Create()
    try { $digest=[BitConverter]::ToString($hash.ComputeHash($SourceBytes)).Replace('-','').ToLowerInvariant() }
    finally { $hash.Dispose() }
    if ($manifest.sha256 -cne $digest) { throw [IO.InvalidDataException]::new('Proof source digest mismatch.') }
    $canonical=[ordered]@{schema=1;api='helen.proof.v1';entry='handler.js';sha256=$digest;compiler='typescript@6.0.3';capabilities=@('fixture.readSnapshot')} | ConvertTo-Json -Depth 3 -Compress
    if ($ManifestText -cne $canonical) { throw [IO.InvalidDataException]::new('Proof manifest must be canonical builder output; duplicate or alternative fields are not accepted.') }
    return [pscustomobject]@{SourceBase64=[Convert]::ToBase64String($SourceBytes);Sha256=$digest}
}
