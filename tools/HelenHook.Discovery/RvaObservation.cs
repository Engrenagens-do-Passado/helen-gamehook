namespace HelenHook.Discovery;

/** @brief Bounded offline RVA observation; does not claim that a running process has these bytes. */
public sealed class RvaObservation {
    /** @brief JSON schema version matching the enclosing image inspection. */
    public int Schema => 1;
    /** @brief Discovery implementation that produced this observation. */
    public string ToolVersion => "helen-discovery/0.1";
    /** @brief Explicitly prevents treating an exploratory read as approved runtime authority. */
    public string Trust => "unapproved-observation";
    /** @brief Captured executable fingerprint tying expected bytes to their exact input. */
    public required string Sha256 { get; init; }
    /** @brief Requested module-relative location, not a raw process pointer. */
    public required uint Rva { get; init; }
    /** @brief Requested byte count, restricted to 1 through 256. */
    public required int Length { get; init; }
    /** @brief Either file-backed or zero-fill; gaps and ambiguous mappings fail instead of fabricating data. */
    public required string Status { get; init; }
    /** @brief Actual disk location, absent only for wholly zero-filled virtual ranges. */
    public required long? FileOffset { get; init; }
    /** @brief Lowercase captured bytes, absent for zero-fill because no disk bytes were observed there. */
    public required string? ExpectedBytes { get; init; }
}
