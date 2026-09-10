. "$PSScriptRoot\Assert-ProofPack.ps1"

# @brief Reads one bounded regular fixture file with write/delete sharing denied for the captured byte snapshot.
function Read-BoundedProofFile([string]$Path,[int]$MaximumBytes) {
    if (([IO.File]::GetAttributes($Path) -band [IO.FileAttributes]::ReparsePoint) -ne 0) { throw [IO.InvalidDataException]::new('Proof files cannot be reparse points.') }
    $stream=[IO.File]::Open($Path,[IO.FileMode]::Open,[IO.FileAccess]::Read,[IO.FileShare]::Read)
    try {
        if ($stream.Length -lt 1 -or $stream.Length -gt $MaximumBytes) { throw [IO.InvalidDataException]::new('Proof file exceeds its byte budget.') }
        $bytes=[byte[]]::new([int]$stream.Length)
        $offset=0
        while ($offset -lt $bytes.Length) {
            $count=$stream.Read($bytes,$offset,$bytes.Length-$offset)
            if ($count -eq 0) { throw [IO.InvalidDataException]::new('Proof file ended before its declared size.') }
            $offset+=$count
        }
        if ($stream.ReadByte() -ne -1) { throw [IO.InvalidDataException]::new('Proof file changed while reading.') }
        return ,$bytes
    } finally { $stream.Dispose() }
}

# @brief Accepts only explicitly selected generated packs under repository output, then validates the exact captured bytes.
function Read-ProofPack([string]$PackRoot) {
    $repo=[IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..\..'))
    $root=[IO.Path]::GetFullPath($PackRoot)
    if (-not $root.StartsWith($repo+'\output\',[StringComparison]::OrdinalIgnoreCase)) { throw [IO.InvalidDataException]::new('Only generated repository fixture packs are accepted.') }
    for ($directory=[IO.DirectoryInfo]::new($root); $null -ne $directory; $directory=$directory.Parent) {
        if (($directory.Attributes -band [IO.FileAttributes]::ReparsePoint) -ne 0) { throw [IO.InvalidDataException]::new('Proof pack ancestors cannot be reparse points.') }
    }
    $manifestBytes=Read-BoundedProofFile (Join-Path $root 'manifest.json') 2048
    $sourceBytes=Read-BoundedProofFile (Join-Path $root 'handler.js') 4088
    try { $text=[Text.UTF8Encoding]::new($false,$true).GetString($manifestBytes) }
    catch { throw [IO.InvalidDataException]::new('Manifest is not UTF-8.', $_.Exception) }
    return Assert-ProofPack -ManifestText $text -SourceBytes $sourceBytes
}
