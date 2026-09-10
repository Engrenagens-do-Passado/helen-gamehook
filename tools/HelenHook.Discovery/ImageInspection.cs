namespace HelenHook.Discovery;

/** @brief Versioned offline identity and layout report derived from one immutable file snapshot. */
public sealed class ImageInspection {
    /** @brief JSON schema version for this discovery-only report. */
    public int Schema => 1;
    /** @brief Tool implementation version, independent of the script capability API. */
    public string ToolVersion => "helen-discovery/0.1";
    /** @brief Observations never authorize native recipes or become published bindings automatically. */
    public string Trust => "unapproved-observation";
    /** @brief Lowercase SHA-256 of exactly the bytes used for all reported fields and reads. */
    public required string Sha256 { get; init; }
    /** @brief Captured file byte count, bounded before allocating the snapshot. */
    public required int FileSize { get; init; }
    /** @brief Validated machine/magic pair, limited to x86 and x64 in this version. */
    public required string Architecture { get; init; }
    /** @brief Preferred base encoded as hexadecimal to preserve 64-bit precision; not a current ASLR address. */
    public required string PreferredImageBase { get; init; }
    /** @brief Declared image extent including alignment, used to bound candidate RVAs. */
    public required uint ImageSize { get; init; }
    /** @brief File-backed header extent used for direct header RVA mapping. */
    public required uint HeaderSize { get; init; }
    /** @brief Read-only collection of structurally checked, nonoverlapping sections. */
    public required IReadOnlyList<SectionInfo> Sections { get; init; }
}
