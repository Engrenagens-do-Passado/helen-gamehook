namespace HelenHook.Discovery;

/** @brief Immutable section layout observed in the captured executable, not a validated runtime binding. */
public sealed class SectionInfo {
    /** @brief Decoded PE section name, emitted using JSON escaping by the presentation layer. */
    public required string Name { get; init; }
    /** @brief Module-relative start of the section's virtual extent. */
    public required uint Rva { get; init; }
    /** @brief Declared virtual byte count before section alignment. */
    public required uint VirtualSize { get; init; }
    /** @brief Captured file offset where initialized bytes begin. */
    public required uint RawOffset { get; init; }
    /** @brief Number of initialized bytes, including any file-alignment padding. */
    public required uint RawSize { get; init; }
    /** @brief Original permission/content flags, not inferred current process protections. */
    public required uint Characteristics { get; init; }
}
